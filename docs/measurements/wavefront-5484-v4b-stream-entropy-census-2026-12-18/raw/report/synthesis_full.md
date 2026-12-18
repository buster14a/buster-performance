# Wavefront #5484 Census V4-B — Full Hardware-Calibrated Synthesis (origin/main @ 7f176179)

## Corpus: `sqlite3` | HW `FUNC_BODY` = `20.50 M` cyc, `364.18 K` total bmiss (Strict Bucket B ~`267.9 K`, `FN_OVERHEAD` = `3.49%` IBS cyc / `5.89%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 506 | 0.61% | 0.51% | 1.23% | 1.22% | 0.90% | 0.93% |
| 1_Assign_Index | 317 | 0.52% | 0.32% | 0.76% | 0.75% | 0.52% | 0.55% |
| 1_Assign_IndexMemb | 654 | 1.85% | 1.28% | 2.46% | 2.45% | 1.36% | 1.46% |
| 1_Assign_Local | 6,880 | 10.25% | 8.36% | 11.14% | 11.06% | 10.19% | 10.16% |
| 1_Assign_MembChain | 566 | 1.01% | 0.87% | 1.03% | 1.02% | 0.74% | 0.72% |
| 1_Assign_Member | 4,346 | 5.89% | 4.65% | 6.66% | 6.62% | 4.29% | 4.20% |
| 1_IncDec | 771 | 0.58% | 0.56% | 1.07% | 1.07% | 0.84% | 0.89% |
| 2_For_Simple | 779 | 2.39% | 2.29% | 1.79% | 1.81% | 1.33% | 1.33% |
| 2_If_Braced | 6,104 | 9.88% | 9.47% | 7.91% | 7.91% | 6.87% | 6.34% |
| 2_If_CallAssign | 547 | 1.33% | 0.94% | 1.25% | 1.24% | 1.54% | 1.52% |
| 2_If_Jump | 1,415 | 1.93% | 1.88% | 1.73% | 1.73% | 1.75% | 1.59% |
| 2_If_Unbraced | 705 | 0.88% | 0.84% | 0.79% | 0.79% | 0.96% | 0.87% |
| 2_Return_Simple | 3,900 | 2.69% | 2.54% | 1.31% | 1.33% | 2.51% | 2.28% |
| 2_Switch_Case_Jump | 4,157 | 2.00% | 2.00% | 1.42% | 1.61% | 1.38% | 1.67% |
| 2_While_Simple | 303 | 0.50% | 0.47% | 0.47% | 0.47% | 0.49% | 0.47% |
| 3_Direct_Call_Stmt | 5,767 | 10.63% | 6.58% | 10.55% | 10.46% | 11.49% | 11.95% |
| 3_Local_Decl_Init | 3,313 | 5.07% | 2.50% | 6.32% | 6.18% | 6.06% | 5.97% |
| 3_Local_Decl_NoInit | 4,519 | 3.07% | 1.80% | 5.28% | 5.13% | 5.34% | 5.16% |
| 4_Braces_Struct | 13,431 | 3.47% | 0.00% | 3.18% | 3.35% | 6.89% | 6.18% |
| 4_Void0_Empty | 7,930 | 9.38% | 0.00% | 0.82% | 0.90% | 3.10% | 2.60% |
| 5_Complex_Fallback | 6,669 | 26.08% | 0.00% | 29.34% | 29.16% | 26.41% | 26.97% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.49% | 3.76% | 4.70% | 5.89% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 42.25% / 31.93% | 42.53% / 30.82% | 145.2K / 100.3K | 31.8K / 28.2K | **+113.5K / +72.1K** | 36.3K / 30.6K | **+108.9K / +69.7K** | **+29.9% / +19.1%** |
| Top-16 | 51.41% / 39.67% | 51.51% / 38.20% | 175.7K / 124.9K | 33.7K / 33.5K | **+142.0K / +91.4K** | 42.8K / 37.5K | **+132.9K / +87.5K** | **+36.5% / +24.0%** |
| Top-32 | 59.97% / 46.95% | 61.97% / 46.99% | 207.2K / 152.2K | 31.4K / 34.7K | **+175.8K / +117.5K** | 47.3K / 42.5K | **+159.9K / +109.7K** | **+43.9% / +30.1%** |
| All-41 | 61.07% / 47.85% | 63.16% / 47.92% | 211.4K / 155.6K | 30.5K / 34.4K | **+180.9K / +121.2K** | 47.8K / 43.2K | **+163.6K / +112.5K** | **+44.9% / +30.9%** |

## Corpus: `raddbg` | HW `FUNC_BODY` = `55.44 M` cyc, `585.70 K` total bmiss (Strict Bucket B ~`386.2 K`, `FN_OVERHEAD` = `3.47%` IBS cyc / `6.06%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 233 | 0.14% | 0.08% | 0.25% | 0.26% | 0.26% | 0.25% |
| 1_Assign_Index | 433 | 0.29% | 0.15% | 0.42% | 0.43% | 0.47% | 0.46% |
| 1_Assign_IndexMemb | 709 | 0.67% | 0.24% | 0.84% | 0.85% | 0.92% | 0.90% |
| 1_Assign_Local | 8,286 | 3.72% | 2.00% | 3.85% | 3.97% | 4.57% | 4.64% |
| 1_Assign_MembChain | 1,106 | 0.78% | 0.55% | 0.65% | 0.66% | 0.66% | 0.68% |
| 1_Assign_Member | 5,458 | 3.02% | 1.36% | 2.99% | 3.06% | 3.43% | 3.47% |
| 1_IncDec | 110 | 0.02% | 0.02% | 0.06% | 0.06% | 0.06% | 0.06% |
| 2_For_Simple | 1,850 | 2.44% | 0.68% | 0.89% | 0.95% | 1.45% | 1.58% |
| 2_If_Braced | 6,217 | 3.92% | 2.77% | 2.42% | 2.51% | 4.57% | 4.59% |
| 2_If_CallAssign | 525 | 0.49% | 0.10% | 0.39% | 0.41% | 0.69% | 0.73% |
| 2_If_Jump | 108 | 0.05% | 0.05% | 0.04% | 0.04% | 0.09% | 0.09% |
| 2_If_Unbraced | 744 | 0.34% | 0.30% | 0.38% | 0.40% | 0.35% | 0.33% |
| 2_Return_Simple | 2,403 | 0.63% | 0.38% | 0.21% | 0.23% | 0.72% | 0.77% |
| 2_Switch_Case_Jump | 13,453 | 2.50% | 2.46% | 1.23% | 1.48% | 1.01% | 1.92% |
| 2_While_Simple | 88 | 0.04% | 0.04% | 0.03% | 0.03% | 0.05% | 0.05% |
| 3_Direct_Call_Stmt | 4,752 | 3.57% | 0.60% | 3.05% | 3.17% | 4.64% | 4.79% |
| 3_Local_Decl_Init | 13,286 | 8.25% | 1.97% | 16.06% | 15.43% | 15.07% | 14.38% |
| 3_Local_Decl_NoInit | 572 | 0.14% | 0.09% | 0.36% | 0.34% | 0.34% | 0.28% |
| 4_Braces_Struct | 24,961 | 2.22% | 0.00% | 3.45% | 3.69% | 5.64% | 6.21% |
| 4_Void0_Empty | 558 | 0.04% | 0.00% | 0.01% | 0.02% | 0.04% | 0.05% |
| 5_Complex_Fallback | 22,484 | 66.73% | 0.00% | 58.94% | 59.52% | 48.18% | 47.71% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.47% | 2.51% | 6.76% | 6.06% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 20.72% / 8.68% | 19.70% / 7.06% | 148.4K / 52.8K | 33.9K / 19.4K | **+114.6K / +33.4K** | 35.2K / 19.2K | **+113.2K / +33.6K** | **+19.3% / +5.7%** |
| Top-16 | 26.59% / 11.34% | 29.10% / 9.24% | 196.9K / 70.3K | 37.0K / 24.4K | **+159.9K / +45.9K** | 41.5K / 23.9K | **+155.4K / +46.3K** | **+26.5% / +7.9%** |
| Top-32 | 30.79% / 13.71% | 33.87% / 12.07% | 231.9K / 89.6K | 36.8K / 28.1K | **+195.1K / +61.5K** | 46.5K / 28.0K | **+185.4K / +61.6K** | **+31.7% / +10.5%** |
| All-41 | 31.01% / 13.86% | 34.12% / 12.23% | 234.1K / 91.1K | 36.6K / 28.2K | **+197.5K / +62.9K** | 46.8K / 28.3K | **+187.3K / +62.8K** | **+32.0% / +10.7%** |

## Corpus: `radbin` | HW `FUNC_BODY` = `12.14 M` cyc, `143.48 K` total bmiss (Strict Bucket B ~`97.6 K`, `FN_OVERHEAD` = `2.59%` IBS cyc / `6.25%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 107 | 0.30% | 0.26% | 0.48% | 0.47% | 0.36% | 0.34% |
| 1_Assign_Index | 186 | 0.57% | 0.27% | 0.74% | 0.74% | 0.97% | 0.92% |
| 1_Assign_IndexMemb | 187 | 0.80% | 0.35% | 0.85% | 0.85% | 1.07% | 1.01% |
| 1_Assign_Local | 3,588 | 7.43% | 4.25% | 8.37% | 8.44% | 7.43% | 7.10% |
| 1_Assign_MembChain | 122 | 0.42% | 0.24% | 0.34% | 0.34% | 0.44% | 0.41% |
| 1_Assign_Member | 1,374 | 3.40% | 2.01% | 3.00% | 3.05% | 3.36% | 3.17% |
| 1_IncDec | 97 | 0.10% | 0.10% | 0.22% | 0.22% | 0.19% | 0.18% |
| 2_For_Simple | 672 | 4.00% | 1.27% | 1.49% | 1.56% | 2.05% | 2.09% |
| 2_If_Braced | 1,624 | 4.72% | 3.76% | 2.78% | 2.86% | 4.72% | 4.68% |
| 2_If_CallAssign | 100 | 0.49% | 0.07% | 0.39% | 0.40% | 0.59% | 0.56% |
| 2_If_Jump | 33 | 0.07% | 0.06% | 0.05% | 0.05% | 0.13% | 0.13% |
| 2_If_Unbraced | 151 | 0.28% | 0.23% | 0.16% | 0.17% | 0.27% | 0.28% |
| 2_Return_Simple | 502 | 0.62% | 0.41% | 0.20% | 0.21% | 0.84% | 0.82% |
| 2_Switch_Case_Jump | 6,428 | 5.38% | 5.33% | 2.52% | 2.84% | 2.21% | 2.89% |
| 2_While_Simple | 80 | 0.18% | 0.15% | 0.10% | 0.11% | 0.19% | 0.19% |
| 3_Direct_Call_Stmt | 1,433 | 5.76% | 0.80% | 4.66% | 4.73% | 5.81% | 4.99% |
| 3_Local_Decl_Init | 3,735 | 10.30% | 3.63% | 19.10% | 18.46% | 14.03% | 15.73% |
| 3_Local_Decl_NoInit | 208 | 0.26% | 0.16% | 0.70% | 0.65% | 0.35% | 0.46% |
| 4_Braces_Struct | 8,281 | 3.09% | 0.00% | 3.21% | 3.37% | 5.53% | 5.61% |
| 4_Void0_Empty | 255 | 0.08% | 0.00% | 0.03% | 0.03% | 0.07% | 0.07% |
| 5_Complex_Fallback | 6,035 | 51.75% | 0.00% | 48.01% | 47.91% | 44.61% | 42.10% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 2.59% | 2.56% | 4.76% | 6.25% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 29.48% / 16.37% | 28.78% / 13.64% | 40.3K / 19.2K | 10.0K / 6.9K | **+30.3K / +12.3K** | 9.8K / 6.6K | **+30.4K / +12.6K** | **+21.2% / +8.8%** |
| Top-16 | 39.59% / 20.17% | 40.56% / 18.27% | 55.8K / 26.6K | 10.7K / 8.1K | **+45.2K / +18.4K** | 11.7K / 7.9K | **+44.1K / +18.6K** | **+30.7% / +13.0%** |
| Top-32 | 44.56% / 23.05% | 45.52% / 21.18% | 64.7K / 31.6K | 10.2K / 9.1K | **+54.5K / +22.5K** | 12.7K / 8.9K | **+51.9K / +22.7K** | **+36.2% / +15.8%** |
| All-41 | 45.07% / 23.34% | 46.16% / 21.58% | 65.9K / 32.3K | 10.2K / 9.1K | **+55.7K / +23.2K** | 12.9K / 9.0K | **+53.0K / +23.3K** | **+36.9% / +16.2%** |

## Corpus: `lnk` | HW `FUNC_BODY` = `21.60 M` cyc, `286.60 K` total bmiss (Strict Bucket B ~`194.9 K`, `FN_OVERHEAD` = `3.21%` IBS cyc / `6.63%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 230 | 0.37% | 0.27% | 0.66% | 0.65% | 0.53% | 0.59% |
| 1_Assign_Index | 312 | 0.66% | 0.38% | 0.85% | 0.84% | 0.77% | 0.83% |
| 1_Assign_IndexMemb | 353 | 1.03% | 0.42% | 1.13% | 1.13% | 1.20% | 1.26% |
| 1_Assign_Local | 3,421 | 4.38% | 2.70% | 5.00% | 5.01% | 4.34% | 4.72% |
| 1_Assign_MembChain | 201 | 0.43% | 0.23% | 0.32% | 0.32% | 0.44% | 0.43% |
| 1_Assign_Member | 2,319 | 3.84% | 2.15% | 3.39% | 3.42% | 3.37% | 3.41% |
| 1_IncDec | 101 | 0.07% | 0.06% | 0.15% | 0.15% | 0.09% | 0.11% |
| 2_For_Simple | 1,083 | 4.30% | 1.65% | 1.63% | 1.67% | 2.20% | 1.93% |
| 2_If_Braced | 2,789 | 5.17% | 3.84% | 3.19% | 3.23% | 4.33% | 4.51% |
| 2_If_CallAssign | 365 | 1.14% | 0.14% | 0.94% | 0.98% | 1.34% | 1.36% |
| 2_If_Jump | 40 | 0.05% | 0.05% | 0.04% | 0.04% | 0.07% | 0.07% |
| 2_If_Unbraced | 142 | 0.15% | 0.15% | 0.09% | 0.09% | 0.10% | 0.11% |
| 2_Return_Simple | 1,613 | 1.34% | 0.88% | 0.48% | 0.50% | 1.25% | 1.31% |
| 2_Switch_Case_Jump | 5,247 | 2.84% | 2.81% | 1.53% | 1.66% | 3.03% | 1.64% |
| 2_While_Simple | 141 | 0.26% | 0.18% | 0.16% | 0.17% | 0.23% | 0.24% |
| 3_Direct_Call_Stmt | 2,823 | 6.96% | 0.86% | 5.88% | 6.10% | 7.61% | 7.19% |
| 3_Local_Decl_Init | 5,703 | 11.35% | 3.04% | 18.14% | 17.56% | 15.13% | 15.22% |
| 3_Local_Decl_NoInit | 458 | 0.35% | 0.14% | 0.85% | 0.78% | 0.56% | 0.54% |
| 4_Braces_Struct | 9,648 | 2.87% | 0.00% | 3.25% | 3.34% | 5.07% | 4.91% |
| 4_Void0_Empty | 363 | 0.08% | 0.00% | 0.03% | 0.03% | 0.05% | 0.05% |
| 5_Complex_Fallback | 9,502 | 52.36% | 0.00% | 49.07% | 49.09% | 42.37% | 42.93% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.21% | 3.24% | 5.92% | 6.63% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 30.18% / 11.65% | 28.22% / 9.83% | 82.0K / 28.7K | 15.1K / 7.8K | **+67.0K / +20.9K** | 15.9K / 7.7K | **+66.1K / +20.9K** | **+23.1% / +7.3%** |
| Top-16 | 38.46% / 16.59% | 35.17% / 13.49% | 105.7K / 40.5K | 17.8K / 12.1K | **+87.8K / +28.4K** | 20.3K / 12.0K | **+85.3K / +28.5K** | **+29.8% / +10.0%** |
| Top-32 | 44.17% / 19.54% | 43.85% / 17.15% | 128.6K / 51.1K | 17.5K / 13.8K | **+111.1K / +37.3K** | 22.7K / 13.8K | **+105.9K / +37.3K** | **+37.0% / +13.0%** |
| All-41 | 44.70% / 19.95% | 44.43% / 17.62% | 130.3K / 52.4K | 17.4K / 14.0K | **+112.9K / +38.4K** | 22.9K / 14.1K | **+107.4K / +38.3K** | **+37.5% / +13.4%** |

## Corpus: `shell` | HW `FUNC_BODY` = `5.96 M` cyc, `91.34 K` total bmiss (Strict Bucket B ~`65.8 K`, `FN_OVERHEAD` = `2.19%` IBS cyc / `5.54%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 65 | 0.27% | 0.23% | 0.46% | 0.45% | 0.49% | 0.48% |
| 1_Assign_Index | 145 | 0.82% | 0.54% | 1.11% | 1.08% | 0.93% | 0.93% |
| 1_Assign_IndexMemb | 86 | 0.69% | 0.53% | 0.75% | 0.74% | 0.65% | 0.65% |
| 1_Assign_Local | 1,632 | 7.70% | 5.35% | 7.53% | 7.45% | 8.26% | 8.34% |
| 1_Assign_MembChain | 193 | 1.25% | 1.02% | 1.03% | 1.03% | 0.74% | 0.74% |
| 1_Assign_Member | 510 | 2.57% | 1.77% | 2.56% | 2.55% | 2.25% | 2.28% |
| 1_IncDec | 311 | 0.74% | 0.71% | 1.36% | 1.32% | 1.14% | 1.12% |
| 2_For_Simple | 188 | 1.95% | 1.87% | 1.28% | 1.31% | 1.49% | 1.18% |
| 2_If_Braced | 1,271 | 7.06% | 6.68% | 4.81% | 4.85% | 5.18% | 4.62% |
| 2_If_CallAssign | 318 | 2.55% | 2.19% | 1.84% | 1.82% | 1.99% | 1.92% |
| 2_If_Jump | 270 | 1.30% | 1.25% | 1.06% | 1.06% | 1.30% | 1.14% |
| 2_If_Unbraced | 280 | 1.34% | 1.24% | 1.08% | 1.08% | 1.46% | 1.28% |
| 2_Return_Simple | 708 | 1.52% | 1.47% | 0.52% | 0.53% | 1.44% | 1.30% |
| 2_Switch_Case_Jump | 1,206 | 2.30% | 2.28% | 1.34% | 1.51% | 3.63% | 2.11% |
| 2_While_Simple | 109 | 0.78% | 0.73% | 0.75% | 0.74% | 0.88% | 0.84% |
| 3_Direct_Call_Stmt | 2,120 | 12.89% | 6.38% | 12.53% | 12.35% | 13.67% | 14.50% |
| 3_Local_Decl_Init | 994 | 5.27% | 3.53% | 6.04% | 6.24% | 7.06% | 8.00% |
| 3_Local_Decl_NoInit | 757 | 2.00% | 1.37% | 2.86% | 3.00% | 3.61% | 4.10% |
| 4_Braces_Struct | 3,120 | 3.00% | 0.00% | 2.24% | 2.32% | 6.81% | 5.69% |
| 4_Void0_Empty | 116 | 0.08% | 0.00% | 0.04% | 0.04% | 0.04% | 0.04% |
| 5_Complex_Fallback | 2,427 | 43.94% | 0.00% | 46.63% | 46.07% | 31.86% | 32.94% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 2.19% | 2.45% | 4.88% | 5.54% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 36.69% / 25.00% | 33.99% / 22.19% | 35.5K / 23.1K | 6.8K / 6.0K | **+28.6K / +17.1K** | 7.8K / 6.5K | **+27.6K / +16.6K** | **+30.2% / +18.2%** |
| Top-16 | 46.10% / 33.45% | 40.90% / 28.18% | 43.5K / 30.0K | 7.0K / 7.4K | **+36.5K / +22.6K** | 9.8K / 8.8K | **+33.7K / +21.2K** | **+36.9% / +23.2%** |
| Top-32 | 52.21% / 38.44% | 48.16% / 34.07% | 49.9K / 35.3K | 6.2K / 7.2K | **+43.6K / +28.0K** | 10.4K / 9.7K | **+39.4K / +25.6K** | **+43.2% / +28.0%** |
| All-41 | 52.99% / 39.13% | 48.90% / 34.66% | 50.7K / 36.0K | 5.9K / 7.2K | **+44.8K / +28.8K** | 10.5K / 9.7K | **+40.2K / +26.3K** | **+44.0% / +28.7%** |

## Corpus: `lua` | HW `FUNC_BODY` = `9.45 M` cyc, `154.20 K` total bmiss (Strict Bucket B ~`107.5 K`, `FN_OVERHEAD` = `3.18%` IBS cyc / `7.49%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 95 | 0.36% | 0.33% | 0.45% | 0.47% | 0.54% | 0.58% |
| 1_Assign_Index | 20 | 0.08% | 0.07% | 0.09% | 0.09% | 0.11% | 0.12% |
| 1_Assign_IndexMemb | 36 | 0.25% | 0.23% | 0.20% | 0.21% | 0.23% | 0.26% |
| 1_Assign_Local | 764 | 3.15% | 2.63% | 2.44% | 2.59% | 3.11% | 3.49% |
| 1_Assign_MembChain | 160 | 0.96% | 0.84% | 0.58% | 0.63% | 0.79% | 0.90% |
| 1_Assign_Member | 514 | 1.95% | 1.68% | 1.31% | 1.41% | 1.42% | 1.55% |
| 1_IncDec | 213 | 0.49% | 0.49% | 0.60% | 0.61% | 0.62% | 0.61% |
| 2_For_Simple | 134 | 0.92% | 0.91% | 0.46% | 0.51% | 0.94% | 0.70% |
| 2_If_Braced | 226 | 1.10% | 1.07% | 0.55% | 0.59% | 1.28% | 1.21% |
| 2_If_CallAssign | 176 | 1.07% | 0.87% | 0.67% | 0.73% | 1.43% | 1.54% |
| 2_If_Jump | 97 | 0.41% | 0.40% | 0.26% | 0.28% | 0.52% | 0.49% |
| 2_If_Unbraced | 254 | 1.06% | 0.99% | 0.66% | 0.71% | 1.46% | 1.40% |
| 2_Return_Simple | 987 | 2.31% | 1.97% | 0.89% | 0.96% | 2.25% | 2.23% |
| 2_Switch_Case_Jump | 1,319 | 4.22% | 2.42% | 3.00% | 3.25% | 4.92% | 2.52% |
| 2_While_Simple | 63 | 0.31% | 0.29% | 0.20% | 0.21% | 0.44% | 0.43% |
| 3_Direct_Call_Stmt | 1,653 | 7.57% | 5.58% | 4.75% | 5.11% | 6.78% | 8.08% |
| 3_Local_Decl_Init | 1,051 | 5.78% | 2.45% | 14.18% | 12.41% | 10.19% | 9.22% |
| 3_Local_Decl_NoInit | 690 | 1.29% | 0.68% | 7.97% | 6.70% | 5.17% | 4.09% |
| 4_Braces_Struct | 2,886 | 1.91% | 0.00% | 1.19% | 1.31% | 4.25% | 3.17% |
| 4_Void0_Empty | 697 | 0.36% | 0.00% | 0.14% | 0.16% | 0.08% | 0.06% |
| 5_Complex_Fallback | 4,428 | 64.45% | 0.00% | 56.03% | 57.06% | 44.66% | 48.65% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.18% | 3.73% | 5.77% | 7.49% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 21.75% / 14.01% | 23.76% / 12.19% | 35.7K / 22.3K | 5.6K / 4.7K | **+30.1K / +17.5K** | 5.9K / 4.7K | **+29.9K / +17.5K** | **+19.4% / +11.4%** |
| Top-16 | 29.26% / 20.27% | 35.45% / 19.76% | 52.7K / 34.9K | 6.5K / 5.9K | **+46.2K / +29.0K** | 8.0K / 6.6K | **+44.7K / +28.4K** | **+29.0% / +18.4%** |
| Top-32 | 33.01% / 23.66% | 39.05% / 23.08% | 60.2K / 41.9K | 6.4K / 6.2K | **+53.8K / +35.7K** | 8.6K / 7.3K | **+51.7K / +34.6K** | **+33.5% / +22.5%** |
| All-41 | 33.28% / 23.90% | 39.26% / 23.26% | 60.8K / 42.4K | 6.4K / 6.3K | **+54.4K / +36.1K** | 8.6K / 7.4K | **+52.2K / +35.0K** | **+33.8% / +22.7%** |

## Corpus: `musl` | HW `FUNC_BODY` = `24.28 M` cyc, `389.80 K` total bmiss (Strict Bucket B ~`272.9 K`, `FN_OVERHEAD` = `3.09%` IBS cyc / `5.11%` LBR bmiss)

### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)
| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1_Assign_Deref | 346 | 0.72% | 0.53% | 1.12% | 1.15% | 0.90% | 0.96% |
| 1_Assign_Index | 346 | 1.07% | 0.56% | 1.25% | 1.27% | 1.05% | 1.13% |
| 1_Assign_IndexMemb | 305 | 1.15% | 0.93% | 0.97% | 1.00% | 0.79% | 0.83% |
| 1_Assign_Local | 3,983 | 8.61% | 4.69% | 8.14% | 8.47% | 8.59% | 8.68% |
| 1_Assign_MembChain | 181 | 0.59% | 0.39% | 0.30% | 0.33% | 0.39% | 0.37% |
| 1_Assign_Member | 939 | 2.29% | 1.31% | 1.68% | 1.78% | 1.81% | 1.78% |
| 1_IncDec | 387 | 0.43% | 0.38% | 0.73% | 0.73% | 0.59% | 0.64% |
| 2_For_Simple | 378 | 1.77% | 1.61% | 0.73% | 0.81% | 1.18% | 1.02% |
| 2_If_Braced | 1,460 | 4.13% | 3.28% | 2.17% | 2.31% | 3.21% | 2.87% |
| 2_If_CallAssign | 222 | 1.01% | 0.48% | 0.57% | 0.63% | 1.33% | 1.17% |
| 2_If_Jump | 1,217 | 2.84% | 2.52% | 2.03% | 2.15% | 2.46% | 2.25% |
| 2_If_Unbraced | 1,022 | 2.24% | 1.91% | 1.33% | 1.43% | 2.03% | 1.80% |
| 2_Return_Simple | 3,541 | 5.09% | 3.52% | 2.33% | 2.50% | 3.64% | 3.55% |
| 2_Switch_Case_Jump | 2,137 | 2.05% | 2.05% | 0.77% | 0.90% | 1.80% | 1.42% |
| 2_While_Simple | 149 | 0.43% | 0.35% | 0.29% | 0.31% | 0.45% | 0.42% |
| 3_Direct_Call_Stmt | 1,554 | 4.39% | 1.92% | 2.63% | 2.96% | 5.25% | 4.73% |
| 3_Local_Decl_Init | 879 | 2.50% | 1.59% | 8.27% | 7.30% | 4.50% | 5.00% |
| 3_Local_Decl_NoInit | 1,967 | 3.19% | 1.91% | 16.82% | 14.52% | 6.97% | 8.21% |
| 4_Braces_Struct | 3,389 | 2.00% | 0.00% | 1.13% | 1.24% | 2.96% | 2.60% |
| 4_Void0_Empty | 280 | 0.09% | 0.00% | 0.03% | 0.03% | 0.05% | 0.05% |
| 5_Complex_Fallback | 7,708 | 53.40% | 0.00% | 43.63% | 44.94% | 44.88% | 45.29% |
| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | 3.09% | 3.24% | 5.00% | 5.11% |

### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling
| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Top-8 | 24.37% / 16.27% | 29.17% / 18.29% | 100.1K / 64.8K | 12.2K / 9.7K | **+87.9K / +55.2K** | 12.9K / 9.8K | **+87.3K / +55.0K** | **+22.4% / +14.1%** |
| Top-16 | 34.25% / 22.88% | 39.60% / 25.44% | 139.0K / 91.3K | 13.8K / 11.8K | **+125.2K / +79.5K** | 16.5K / 12.9K | **+122.6K / +78.4K** | **+31.4% / +20.1%** |
| Top-32 | 43.08% / 29.01% | 50.81% / 32.35% | 177.4K / 117.6K | 12.2K / 11.9K | **+165.2K / +105.6K** | 18.7K / 14.9K | **+158.7K / +102.6K** | **+40.7% / +26.3%** |
| All-41 | 44.51% / 29.93% | 52.11% / 33.03% | 182.5K / 120.4K | 11.7K / 11.7K | **+170.7K / +108.7K** | 18.8K / 15.1K | **+163.7K / +105.3K** | **+42.0% / +27.0%** |

