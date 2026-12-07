// xenithium-probe: the run-wide flags that set a qwen38 model command's ModelOptions the same way in every command.
#pragma once

#include <stdexcept>
#include <string>

#include "xenithium/arch/qwen38/model.hpp"

#include "probe.hpp"

// The server's qwen38 prompt flags: --qsa-prefill simd|xmx and --qsa-prefill-rows N (ModelOptions::qsa_prefill /
// qsa_prefill_rows), --prefill-owner-rows 0|1 (prefill_owner_rows_tp2), --ple-read-ahead 0|1 (ple_read_ahead), --ple-ram 0|1 (ple_ram).
inline void apply_q38_flags(xenithium::arch::qwen38::ModelOptions &mo) {
  namespace k = xenithium::kernels;
  if (g_q38_qsa_prefill != "simd" && g_q38_qsa_prefill != "xmx") throw std::invalid_argument("--qsa-prefill " + g_q38_qsa_prefill + ": simd or xmx");
  mo.qsa_prefill = g_q38_qsa_prefill == "xmx" ? k::QsaPrefillAttn::xmx : k::QsaPrefillAttn::simd;
  mo.qsa_prefill_rows = g_q38_qsa_prefill_rows;
  mo.prefill_owner_rows_tp2 = g_q38_prefill_owner_rows;
  mo.ple_ram = g_q38_ple_ram;
  mo.ple_read_ahead = g_q38_ple_read_ahead && !g_q38_ple_ram;
}
