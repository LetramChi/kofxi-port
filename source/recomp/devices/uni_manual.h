#pragma once

// Configure the explicitly requested KOF XI C implementations from KOFXI_C_FUNCS.
// Called once during runtime setup, before the first guest instruction executes.
void kofxi_configure_manual_functions();
