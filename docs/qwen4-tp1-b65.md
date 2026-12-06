# Qwen4-35B-A3B on one Arc Pro B65: setup and speeds

This page covers Qwen4-35B-A3B served on one Intel Arc Pro B65 (32 GB, 20 Xe-cores, 608 GB/s) at TP1. All
10,240 experts fit in VRAM. It has three parts: how to build the model, how to launch the server, and what each
change on this branch contributed. It builds on the Qwen4 support in [qwen4-run.md](qwen4-run.md) and
[qwen4-speed.md](qwen4-speed.md), which target two cards.

Results (xenithium-bench `run --suite quick`, method v1, one card):

| | Decode, benchmark mix | Decode, agentic mix | Prefill 2K | Prefill 8K | Prefill 32K | Prefill 64K\* |
|---|---|---|---|---|---|---|
| Start: qwen4 branch, GDN int4, XMX QSA prefill (arm M) | 291 | 287 | 4,343 | 4,494 | 4,324 | - |
| This branch, the launch below (arm X) | **307** | **290** | **5,217** | **6,481** | **6,399** | **~6,260** |

\* 64K is a cold-prompt probe: time to first token over a 240,000-character document.

Output is unchanged. The held-out perplexity of the prompt path (`xenithium-probe model ... --ppl eval.bin --rows
pf`) is 2.8293 before and after every same-bits change listed below.

## 1. Model

The model is RTN int4 g128 (symmetric) experts with a GPTQ int4 GDN trunk. The PLE n-gram table is baked to int8 and
held in host RAM.

```sh
SRC=/path/to/Qwen4-35B-A3B          # the BF16 checkpoint
OUT=/path/to/Qwen4-35B-A3B-Int4-RTN-xen
PLE8=/path/to/Qwen4-35B-A3B-ple-int8
./build/xenithium-bake rtn      --src $SRC --out $OUT
./build/xenithium-bake ple      --src $SRC --out $PLE8          # int8 n-gram table (21 GB instead of ~38 GiB BF16)
./build/xenithium-bake assemble --src $SRC --out $OUT --ple $PLE8

# GDN projections to int4 GPTQ: capture calibration inputs, then solve (~95 min on 16 cores)
./build/xenithium-probe model --model $OUT --tp 1 --ppl calib.bin --rows 4 --gdn-cap gdn.xgc --generate 0
./build/xenithium-bake gdn4-calib --capture gdn.xgc --src $OUT --out $OUT-gdn4
```

`calib.bin` is any token-chunk file the probe's `--ppl` reads. We used about 2M tokens of source code and prose.
Measured against GDN RTN, the GPTQ GDN cuts the relative output error from 0.091 to 0.039. The DFlash 2 drafter is
`RadixArk/Qwen4-35B-A3B-Dflash2`.

## 2. Launch

```sh
XEN_QSA_PF_XMX=3 XEN_QSA_PF_BATCH=4096 XEN_QSA_PF_GRF=256 XEN_QSA_PF_QG=1 \
XEN_MOE_PF_FUSED=32 \
XEN_PF_ONEDNN=2048 XEN_PF_ONEDNN_SLOTS=160 \
XEN_MOE_DEC_KS=8,1 XEN_HC_DEC_KS=0,1 XEN_GDN_DEC_KS=8,0 \
./build/xenithium-server --model $OUT-gdn4 --tp 1 --card 0 --slots 4 \
  --context 524288 --kv-pool-tokens 786432 --kv int8-v4 \
  --ple-ram 1 --gdn-w4 int4 --prefill-moe w4a8 --prefill-chunk 8192 \
  --lm-head int4-rescore --lm-head-tiles 16 \
  --drafter 1 --drafter-model /path/to/Qwen4-35B-A3B-Dflash2 --drafter-feat-tap 1 \
  --vision 1 --vision-max-pixels 1048576 --vision-images 16 --media-urls 0
```

| Setting | Why |
|---|---|
| `--kv int8-v4` | V as int4 codes. The 8.5 GiB pool leaves room for every expert in VRAM. |
| `--kv-pool-tokens 786432` | With 8K prompt chunks, a 1M pool pushes ~1,300 experts to host RAM. At 786K all of them stay on the card (9,941 of 10,240 with vision on). |
| `--prefill-chunk 8192` | +2 % prefill over 4096 at 32K and 64K. 16384 spills experts and is 3 % slower at 64K. |
| `XEN_PF_ONEDNN=2048 XEN_PF_ONEDNN_SLOTS=160` | Prompt GEMMs 2,048+ columns wide on oneDNN: GDN projections 63.8 -> 52.5 ms per 4K chunk, same bits. Keep at least 160 repack slots: 64 thrash and halve 2K prefill. |
| `--lm-head int4-rescore --lm-head-tiles 16` | Decode head: an int4 copy ranks the vocabulary, the top 16 tiles are rescored in int8. LM head 0.81 -> 0.51 ms a step. |
| `XEN_*_DEC_KS` | Decode k splits for MoE, HC and GDN on one card. Step time -2 to -7 %. |
| `--ple-ram 1` | The int8 n-gram table in host RAM, not VRAM or NVMe. |
| `--vision 1 ...` | Image input. It costs ~300 experts of VRAM. Decode is unchanged, and the 2K prefill comes out about 3 % lower in arm V. |

## 3. What changed (commits on this branch, oldest first)

| Commit | Change | Effect on one B65 | Bits |
|---|---|---|---|
| `ef3cb90` | qwen38: int4 GDN prompt reads on W4A8 (`--prefill-w4 a8`) | prompt GDN projections on int8 XMX | numerics opt-in, ppl gated |
| `2628cf9` | qsa: 8 q heads per kv head read K by cache lines only on the split | fixes the 8-head TP1 path | same |
| `ac2fa35` | qwen38: `--ple-ram 0\|1` | int8 n-gram table in host RAM: decode +7 %, prefill +71 % vs BF16 on NVMe | same |
| `b1bf4be` | moe: the fused W4A8 prefill expert kernel at TP1 (`XEN_MOE_PF_FUSED=32`) | prefill +12 % | same |
| `34a01de` | `XEN_MOE_DEC_KS` / `XEN_HC_DEC_KS` | decode step -2 to -5 % | fp32 order only |
| `f3defe3` | `--lm-head int4-rescore` | LM head 0.81 -> 0.51 ms a step | rescored in int8 |
| `11b985f` | gdn_scan: L1 prefetch of the fused norm's z rows and the next chunk (`XEN_GDN_SCAN_PF`, on) | GDN state 46.6 -> 40.4 ms per 4K chunk | same |
| `400e9c0` | `XEN_GDN_DEC_KS` | decode GDN 1.89 -> 1.79 ms a step | fp32 order only |
| `6f3b575` | QSA score in quads (one K load per 16 rows), score/select batches as large as the buffer, MoE combine 4 column chunks per item | score 34.6 -> 29.2 ms, select 25.6 -> 24.2, host submit 97 -> 67, combine 23.5 -> 16.1 (per 4K chunk at 57K) | same |
| `9028c5c` | moe: TP1 fused W4A8 at 32 threads per work-group, one gate/up tile each (`XEN_MOE_PF_TI=16` for the old form) | MoE 214 -> 188 ms per 8K chunk; prefill +2-3 % | same |
| `1d1380c` | gdn_scan: state kernel at 64 KB SLM (Kt lo read from L1) | at 80 KB only one work-group fit an Xe-core, so 32 heads ran in two waves: state 80 -> 65 ms per 8K chunk, prefill +1.2-1.4 % | same |

Where a prompt chunk's time goes now (8K rows at 57K context, ms):

| Part | Time |
|---|---|
| QSA | attention 254, score 61, select 49, prep 25, o_proj 14 |
| GDN | projections 102, prep 40, scan pre 55, state 65, out + sum 36 |
| MoE | fused 188, shared 29, combine 31 |
| HC mixers | up + mix 111, combine + norm 64, down 61 |

## 4. Tried and dropped

- QSA prefill attention with 16- or 8-bit integer codes instead of 24 (`QB`/`PB` experiment): 242 -> 232 ms at 8/8.
  DPAS is not the bottleneck. A timing run where row pairs share one selection gave 254 -> 251 ms, so the K/V gathers
  already hit cache. A union-of-selections kernel would only save instructions.
- MoE epilogue (the per-128 group scales are 31 % of the fused kernel: 214 -> 147 ms without it). Neither software
  pipelining it nor an exact magic-number int->float conversion moved it. It comes with the W4A8 g128 format.
- HC up + mix: 2 or 4 column tiles per item (no change at 2; register spills at 4), `XEN_HC_ROWS64` (slower). The
  int8 -> bf16 widening of the up weights costs ~24 ms a chunk. A bf16 copy of the weights costs 335 MB of VRAM
  (about 220 experts).
- GDN state at 4 value rows per thread, 32 threads, 128 GRF: 81 -> 245 ms.
- `--prefill-gemm onednn` (the int8 trunk on oneDNN): no gain here.

## 5. Verify

```sh
# prompt-path perplexity (the same-bits gate); 2.8293 on our eval set before and after
XEN_MOE_PF_FUSED=32 ./build/xenithium-probe model --model $OUT-gdn4 --tp 1 --gdn-w4 3 --pf-moe-a8 1 \
  --ppl eval.bin --rows pf --generate 0
# speed
./build/xenithium-bench run --suite quick --url http://127.0.0.1:PORT/v1 --model MODEL_NAME
```
