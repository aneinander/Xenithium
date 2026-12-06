// Xenithium · the catalog's "Diagnostics" settings: logging, profiling and probe switches.
// One entry per setting: the field it fills, its bounds and its description (the help panel and the docs row of
// docs/server-env.md); the default is the field's initialiser.
#include "entries.hpp"

namespace xenithium::settings::entries {

namespace {

constexpr Choice kPfProfileChoices[] = {{"", "off"}, {"1", "1 (host wall per phase)"}, {"2", "2 (device time, barriers)"}, {"3", "3 (GT stamps)"}};
constexpr Choice kQsaPfTilesChoices[] = {{"", "8 tiles (default)"}, {"1", "1 (bits of the generation step)"}};

constexpr Setting kEntries[] = {
    {.key = "XEN_REPORT_LAUNCH", .flag = "--report-launch", .label = "Report the launch (benchmarks)", .group = Group::diagnostics, .kind = Kind::toggle,
     .bind = bind<&serve::Options::report_launch>(), .presence_flag = true,
     .brief = "Shows how the server was started in GET /v1/models (its arguments and every XEN_ variable), so a benchmark's page can say \"Run this "
         "yourself\" with the exact command.\n"
         "\n"
         "Note: the values of key-, token- or password-like names are hidden, but local paths (the model folder) are visible to every client that "
         "can reach the server. Its build, the oneAPI version, the drafter and the cards are reported either way.",
     .docs = "Shows how the server was started in `GET /v1/models` (`launch`: its arguments and every `XEN_` variable), so a benchmark's page can say "
        "\"Run this yourself\" with the exact command.<br><br>Note: `GET /v1/models` needs no API key, so everything in it is visible to every "
        "client that can reach the server (bind `127.0.0.1` to keep it local). Hidden: the value of a name with a key, token, password or auth "
        "part (`XEN_API_KEY`, `--x-token`, `XEN_AUTHORIZATION`), a value that looks like a token whatever its name (`hf_...`, `sk-...`, "
        "`ghp_...`, a JWT, `Bearer ...`), and the password of any URL (`http://user:(hidden)@proxy`). Not hidden: local paths (the model "
        "folder), and a secret that neither its name nor its form gives away: keep those out of the launch, or this off. Reported either way, "
        "without this: the build, the oneAPI version, the drafter, the cards (name, memory, PCI address, driver) and the machine (OS, kernel, "
        "CPU, RAM). The launch repeats only on the same host and paths; `build` is the checkout when it was compiled (`-dirty`: uncommitted "
        "changes then), `unknown` without a checkout (a Docker build without `XEN_BUILD_REV`, or git refusing the folder)."},
    {.key = "XEN_PF_LOG", .label = "Prefill call log", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Diagnostic: one log line per prompt-processing call, part and generation step."},
    {.key = "XEN_PF_PROFILE", .label = "Prefill profile", .group = Group::diagnostics, .kind = Kind::choice,
     .bounds = {.choices = kPfProfileChoices, .empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::layer_pipeline},
     .hidden = true,
     .brief = "qwen38 diagnostic: times every prompt-processing phase.\n"
         "\n"
         "`1`  host time\n"
         "`2`  device time with barriers\n"
         "`3`  GPU clock stamps\n"
         "\n"
         "Takes: - prompt reading speed. Never use it to measure speed."},
    {.key = "XEN_QSA_PF_TILES", .label = "Prompt attention tiling", .group = Group::diagnostics, .kind = Kind::choice,
     .bounds = {.choices = kQsaPfTilesChoices, .empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::qsa_prompt},
     .hidden = true,
     .brief = "qwen38 numerics switch for the prompt's attention.\n"
         "\n"
         "`empty`  the faster 8-tile prompt attention (the default)\n"
         "`1`  the generation step's tiling: bit-equal to it\n"
         "\n"
         "Gives (1): + bit-equality of prompt reading with generation.\n"
         "Takes (1): - a little prompt reading speed."},
    {.key = "XEN_DEC_PROFILE", .label = "Decode profile", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::layer_pipeline}, .hidden = true,
     .brief = "qwen38 diagnostic: GPU clock stamps around every module of the generation step. The log gets one line of times per module every 512 "
         "steps.\n"
         "\n"
         "Takes: - decode speed. Never use it to measure speed."},
    {.key = "XEN_MOE_DEC_KS", .label = "Decode MoE k splits", .group = Group::diagnostics, .kind = Kind::text, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::layer_pipeline}, .hidden = true,
     .brief = "qwen38 tuning switch: the generation step's MoE k splits as `gate_up,down` (0 = the kernel's own: 8 and 2).\n"
         "\n"
         "`empty`  the kernel's splits (the default)\n"
         "`8,1`  one Arc Pro B65 with Qwen4-35B-A3B: MoE 3.56 -> 3.32 ms per 9-row verify step\n"
         "\n"
         "Output: a down split of 1 sums in another fp32 order; gate_up splits keep the bits."},
    {.key = "XEN_HC_DEC_KS", .label = "Decode HC mixer k splits", .group = Group::diagnostics, .kind = Kind::text, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::layer_pipeline}, .hidden = true,
     .brief = "qwen38 tuning switch: the generation step's HC mixer k splits as `down,up` (0 = the mixer's own).\n"
         "\n"
         "`empty`  the mixer's splits (the default)\n"
         "`0,1`  one Arc Pro B65 with Qwen4-35B-A3B: HC 1.215 -> 1.178 ms per 9-row verify step\n"
         "\n"
         "Output: identical."},
    {.key = "XEN_GDN_DEC_KS", .label = "Decode GDN k splits", .group = Group::diagnostics, .kind = Kind::text, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::layer_pipeline}, .hidden = true,
     .brief = "qwen38 tuning switch: the generation step's GDN projection k splits as `qkvz,out` (0 = the automatic split).\n"
         "\n"
         "`empty`  the automatic splits (the default)\n"
         "`8,0`  one Arc Pro B65 with Qwen4-35B-A3B, int4 GDN: GDN 1.894 -> 1.786 ms per 9-row verify step\n"
         "\n"
         "Output: another fp32 summation order per split."},
    {.key = "XEN_DRAFT_GRAPHS", .label = "Drafter pass graphs kept", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 4, .empty_ok = true}, .delivery = Delivery::environment, .hidden = true,
     .brief = "Block drafter (DFlash 2 / DSpine): the most recorded drafter-pass graphs kept on the cards (a number, at least 4; default `96`, `72` "
         "with XEN_STEP_GRAPHS). Each holds about 10 MiB per card; once the cap is reached the least recently used one is dropped, and the log "
         "says so once.\n"
         "\n"
         "Lower: + VRAM headroom on tight cards. Takes: - a recording (~20-40 ms) whenever a dropped step shape comes back.\n"
         "Output: the same.",
     .docs = "Block drafter (DFlash 2 / DSpine): the most recorded drafter-pass graphs kept on the cards (a number, at least 4; default `96`, `72` "
        "with `XEN_STEP_GRAPHS`). Each holds about 10 MiB per card; once the cap is reached the least recently used one is dropped, and the log "
        "says so once.<br><br>Lower: + VRAM headroom on tight cards. Takes: - a recording (~20-40 ms) whenever a dropped step shape comes "
        "back.<br>Output: the same."},
    {.key = "XEN_STEP_GRAPHS_MAX", .label = "Decode step graphs kept", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 4, .empty_ok = true}, .unit = "graphs", .delivery = Delivery::environment, .needs = {Capability::dense_step},
     .hidden = true,
     .brief = "The most decode step graphs kept (XEN_STEP_GRAPHS 1); the least recently replayed is dropped at the cap.\n"
         "\n"
         "`empty`  32 (the default)\n"
         "\n"
         "Lower: + VRAM headroom. Takes: - more re-recordings (~42 ms each) when step shapes vary.\n"
         "Limits: at least 4.\n"
         "Output: the same.",
     .docs = "The most qwen35 step graphs kept (default `32`, at least 4); the least recently replayed is dropped at the cap."},
    {.key = "XEN_GRAPH_ROOM_MIB", .label = "Decode step graphs: VRAM room", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 0, .empty_ok = true}, .unit = "MiB", .delivery = Delivery::environment, .needs = {Capability::dense_step},
     .hidden = true,
     .brief = "Decode step graphs (XEN_STEP_GRAPHS 1): below this much free VRAM on the tighter card, each new step graph first drops 4 old ones. A "
         "recording that fails drops all of them and runs that step without a graph.\n"
         "\n"
         "`empty`  128 MiB (the default)\n"
         "\n"
         "Higher: + VRAM headroom for everything else. Takes: - fewer step graphs kept on tight cards.\n"
         "Output: the same.",
     .docs = "qwen35 step graphs: below this much free VRAM on the tighter card (default `128`), each new step graph first drops 4 old ones. A "
        "recording that fails drops all of them and runs that step without a graph."},
    {.key = "XEN_REQ_LOG", .label = "Request log", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Diagnostic: one `REQ_DONE` log line per finished request with its slot, prompt and cached tokens, tokens generated, time to first "
         "token, decode time and speed, verifier steps and tokens per step, the average number of streams beside it, and why it finished.\n"
         "\n"
         "Takes: nothing measurable (one line per request)."},
    {.key = "XEN_TOOL_PARSE_LOG", .label = "Tool call parse log", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Diagnostic for tool calls: one `TOOL_PARSE_MISS` log line per finished reply of a request with tools that returned no call although its "
         "text looks like one, and one `TOOL_PARSE_RECOVERED` line when a call was read from a malformed form. Each line names the reason and "
         "carries the last 600 bytes of the generated text.\n"
         "\n"
         "Takes: nothing measurable. The log holds part of the replies.",
     .docs = "Diagnostic for tool calls: one `TOOL_PARSE_MISS` log line per finished reply of a request with tools that returned no call although its "
        "text looks like one (`<tool_call>`, `<function=` or `<parameter=` in it, call markup the parser saw, or an answer that ends on `:` at a "
        "stop), and one `TOOL_PARSE_RECOVERED` line when a call was read from a malformed form. Each line names the reason and carries the last "
        "600 bytes of the generated text.<br><br>Takes: nothing measurable. The log holds part of the replies."},
    {.key = "XEN_PC_LCP_LOG", .label = "Prefix cache placement log", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Diagnostic for the prefix cache: one log line per request placement with every slot's common prefix with the prompt and its snapshots. "
         "Tells an evicted snapshot from a prompt that differs earlier.\n"
         "\n"
         "Takes: nothing measurable (one line per request).",
     .docs = "Diagnostic: one log line per request placement with every slot's common prefix with the prompt and its snapshots (a mark is `m`, one "
        "the trained page selection cannot continue selecting is `u`). Tells an evicted snapshot from a prompt that differs earlier."},
    {.key = "XEN_DEPTH_TRACE", .label = "Adaptive depth log", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Diagnostic for the adaptive draft depth (XEN_ADAPTIVE_DEPTH): a log line each time it changes the depth or the drafter layers used at a "
         "stream count, with the tokens per millisecond before and after.\n"
         "\n"
         "Takes: nothing measurable."},
    {.key = "XEN_QSA_TRIAL_ROUTE_LOG", .label = "Trained selection route log", .group = Group::diagnostics, .kind = Kind::toggle,
     .bounds = {.empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::trained_select},
     .hidden = true,
     .brief = "Trained page selection diagnostic: one log line per stream per verifier step with the route its attention took and why: `covered` or "
         "`covered-tree` (selected), `short` (under the threshold), `incomplete` (history missing, e.g. resumed from the cache), `tree` (tree "
         "steps without XEN_TRAINED_QSA_TREE), `mixed`.\n"
         "\n"
         "Takes: - decode speed (very verbose). Never use it to measure speed."},
    {.key = "XEN_QSA_PACK_CHECK", .label = "Gather pack check", .group = Group::diagnostics, .kind = Kind::integer, .bounds = {.lo = 0, .empty_ok = true},
     .unit = "steps", .delivery = Delivery::environment, .needs = {Capability::trained_select}, .hidden = true,
     .brief = "Trained page selection diagnostic: for the first N steps on card 0, reads back the packed attention entries and checks them against a "
         "host reference; the log reports mismatches.\n"
         "\n"
         "`0`  off (the default)\n"
         "\n"
         "Takes: - decode speed during the checked steps (waits on the card)."},
    {.key = "XEN_QSA_SCORE_CHECK", .label = "XMX score check", .group = Group::diagnostics, .kind = Kind::integer, .bounds = {.lo = 0, .empty_ok = true},
     .unit = "steps", .delivery = Delivery::environment, .needs = {Capability::trained_select}, .hidden = true,
     .brief = "Trained page selection diagnostic: for the first N XMX scoring passes on card 0, also computes the scores with the vector scorer and "
         "logs how far the two differ.\n"
         "\n"
         "`0`  off (the default)\n"
         "\n"
         "Needs: XEN_QSA_XMX_SCORE 1 and XEN_TRAINED_QSA_POOL_FP16 1.\n"
         "Takes: - decode speed during the checked steps."},
    {.key = "XEN_PF_DENSE_ONEDNN_LOG", .label = "oneDNN dense prompt GEMM log", .group = Group::diagnostics, .kind = Kind::toggle,
     .bounds = {.empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::moe_numerics},
     .hidden = true,
     .brief = "qwen38 diagnostic for the oneDNN prompt GEMMs of the dense trunk (XEN_PREFILL_GEMM onednn): one line per new matrix shape saying "
         "whether oneDNN or the engine's own kernel runs it (oneDNN is kept only where it gives the engine's bits)."},
    {.key = "XEN_PF_DENSE_ONEDNN_SLOTS", .label = "oneDNN dense repack slots", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 1, .hi = 64, .empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::moe_numerics},
     .hidden = true,
     .brief = "qwen38, oneDNN prompt GEMMs of the dense trunk: how many repacked weight matrices stay cached on each card.\n"
         "\n"
         "`empty`  4 (the default)\n"
         "\n"
         "More: + fewer repacks during long prompts; - VRAM (one largest int8 matrix per slot)."},
    {.key = "XEN_PF_ONEDNN_SLOTS", .label = "oneDNN int4 repack slots", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 1, .hi = 512, .empty_ok = true}, .delivery = Delivery::environment, .hidden = true,
     .brief = "The int4 prompt GEMMs on oneDNN (XEN_PREFILL_GEMM onednn): how many repacked int4 weight matrices stay cached on each card.\n"
         "\n"
         "`empty`  2 (the default)\n"
         "\n"
         "More: + fewer repacks per prompt call; - VRAM (one repacked matrix per slot)."},
    {.key = "XEN_PF_ONEDNN", .label = "oneDNN int4 prefill from columns", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 0, .empty_ok = true}, .delivery = Delivery::environment, .hidden = true,
     .brief = "Probe switch: the int4 prefill GEMMs of at least this many output columns run on oneDNN (0 = off). The server sets the route itself "
         "(`XEN_PREFILL_GEMM`); a value here is only its initial state."},
    {.key = "XEN_PF_ONEDNN_MIN_M", .label = "oneDNN int4 prefill from rows", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 1, .empty_ok = true}, .delivery = Delivery::environment, .hidden = true,
     .brief = "Probe switch: the rows per call below which the int4 prefill GEMMs keep the engine's body (default `1024`). The server sets it itself "
         "(`XEN_PREFILL_GEMM_ROWS`); a value here is only its initial state."},
    {.key = "XEN_PF_DENSE_ONEDNN", .label = "oneDNN dense prefill from rows", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 0, .empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::moe_numerics}, .hidden = true,
     .brief = "Probe switch: the rows per call from which the int8 dense prefill GEMMs try oneDNN (0 = off). Servers set the route themselves; a value "
         "here is only its initial state."},
    {.key = "XEN_GDN_SCAN_PF", .label = "GDN scan L1 prefetch", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Prompt GDN scan: L1 prefetch of the fused norm's z rows and of the next chunk's staged blocks.\n"
         "\n"
         "`empty`  on (the default)\n"
         "`0`  off\n"
         "\n"
         "Output: identical (prefetches only)."},
    {.key = "XEN_GDN_SCAN_SLM80", .label = "GDN scan 80 KB staging", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .hidden = true,
     .brief = "Prompt GDN scan state kernel: the old 80 KB SLM staging (one work-group an Xe-core) instead of 64 KB (two).\n"
         "\n"
         "`empty`  64 KB (the default)\n"
         "`1`  80 KB\n"
         "\n"
         "Output: identical."},
    {.key = "XEN_QSA_SCORE_Q", .label = "QSA prompt score in quads", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::qsa_prompt}, .hidden = true,
     .brief = "qwen38 prompt QSA score: a work-group scores 4 consecutive 4-row groups from one K load.\n"
         "\n"
         "`empty`  on (the default)\n"
         "`0`  one group a work-group\n"
         "\n"
         "Output: identical (the same DPAS sequence)."},
    {.key = "XEN_QSA_SEL_BATCH", .label = "QSA prompt select batches", .group = Group::diagnostics, .kind = Kind::toggle, .bounds = {.empty_ok = true},
     .delivery = Delivery::environment, .needs = {Capability::qsa_prompt}, .hidden = true,
     .brief = "qwen38 prompt QSA score + select: as many 64-row batches a launch as the score buffer holds at the call's stride.\n"
         "\n"
         "`empty`  on (the default)\n"
         "`0`  64 rows a launch\n"
         "\n"
         "Output: identical."},
    {.key = "XEN_MOE_COMBINE_CI", .label = "MoE prompt combine chunks", .group = Group::diagnostics, .kind = Kind::integer,
     .bounds = {.lo = 1, .hi = 8, .empty_ok = true}, .delivery = Delivery::environment, .needs = {Capability::moe_numerics}, .hidden = true,
     .brief = "The one-card MoE prompt combine: 64-column chunks per work item (1, 2, 4 or 8).\n"
         "\n"
         "`empty`  4 (the default)\n"
         "\n"
         "Output: identical."},
};

}  // namespace

std::span<const Setting> diagnostics() { return kEntries; }

}  // namespace xenithium::settings::entries
