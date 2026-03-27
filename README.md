# Equities Data Pipeline (GT)

Legacy C++ codebase for equities tick-data processing, validation, monitoring, and model-signal workflows.

Development is archived/frozen (last active around 2022), but the repository still contains the full build graph, runtime framework, and operations scripts.

## What this repo does

At a high level, this codebase provides:

- Tick-level data conversion/normalization tools (quotes, trades, order books)
- Data quality checks and operational monitoring
- Market return series generation
- Model sample generation, fitting, and analysis workflows
- Reporting/cronjob automation around order summaries and web monitoring

It is centered around two runtime engines:

- `HCore`: historical/monitoring and market-data quality pipelines
- `MCore`: model/signal/fitting pipelines

## Architecture

```mermaid
flowchart LR
  A[Raw feeds and reference data] --> B[jl_bin / jl_tickData converters]
  B --> C[Tick data on shared storage]
  C --> D[HCore pipelines<br/>HInit -> HTickRead -> H* modules]
  C --> E[MCore pipelines<br/>MInitModel -> M* modules]
  D --> F[Data OK checks, monitoring, returns, order analytics]
  E --> G[Sample generation, fitting, signal outputs]
  F --> H[Cronjobs and report artifacts]
  G --> H
```

## Repository layout

| Path | Purpose |
|---|---|
| `source/include` | Public headers for all in-repo libraries |
| `source/src` | Library implementations (core frameworks + modules) |
| `source/bin` | CLI entrypoints/executables |
| `scripts` | Shell automation for model/param workflows and ops helpers |
| `cronjobs` | Monitoring/reporting jobs (Python, ROOT macros, batch files) |
| `dbacc` | DB access/query project assets (`.dbp`, `.dtq`) |
| `guis` | GUI-related configs/resources |
| `CMakeLists.txt` | Top-level build graph |

## Build and dependencies

This is a legacy CMake project.

- CMake minimum: `2.8`
- C++ standard flag: `-std=c++11`
- Output dirs: `build/bin` and `build/lib64` (configured as `${PROJECT_BINARY_DIR}/bin` and `${PROJECT_BINARY_DIR}/lib64`)

### External dependencies (from CMake and includes)

| Dependency | Evidence in repo | Notes |
|---|---|---|
| ROOT | `find_package(ROOT)` + ROOT headers (`TFile`, `TH1`, etc.) | Required by GUI/monitoring and several analytics modules |
| Boost (`thread`, `filesystem`) | `find_package(Boost COMPONENTS thread filesystem)` | Used broadly for threading/filesystem |
| OptionLibs (`tickdata`, `optionclasses`) | Linked in `source/bin/CMakeLists.txt`; headers `optionlibs/TickData.h` | Core tick-data/time/exchange abstractions |
| ODBC / DB connectivity | `GODBC` usage + `dbacc` assets | Used by utilities and monitoring scripts |

### Typical build commands

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Runtime model

### Config-driven module orchestration

Both `hf` (`HCore`) and `mx` (`MCore`) run config-defined module chains:

```mermaid
flowchart TD
  A[Config file + CLI -a overrides] --> B[HPreprocessor]
  B --> C[HConfig parser]
  C --> D[Instantiate modules by execOrder]
  D --> E[beginJob]
  E --> F{loopingOrder}
  F -->|mdt| G[market -> date -> ticker]
  F -->|dmt| H[date -> market -> ticker]
  G --> I[endMarket/endDay/endJob]
  H --> I
```

Key implementation points:

- `HPreprocessor` supports `set`, `call`, and `foreach` preprocessing
- `HConfig` parses `talk main` module blocks + per-module option blocks
- `HCore` and `MCore` dispatch lifecycle hooks (`beginJob`, `beginMarket`, `beginDay`, `beginTicker`, etc.)
- Ticker-level multithreading is supported in both cores

### Config DSL quick reference

| Construct | Meaning |
|---|---|
| `talk main ... exit` | Declares pipeline modules and execution order |
| `module ClassName [moduleName] [execOrder]` | Adds module instance |
| `talk ModuleName ... exit` | Sets module options |
| `set name value...` | Preprocessor variable assignment |
| `call other.conf` | Include another config file |
| `foreach token list { ... }` | Expand repeated config blocks |

### Minimal `mx`-style example

```text
call base_dir.conf
talk main
  module MInitModel
  module MTickReadIndex
  module MFitIndexAR
exit

talk MInitModel
  model US
  udate 20240131
  ndates 20
exit
```

## Library modules

Repository contains 25 library directories under `source/src`; 18 are in the default build.

### Default-built libraries (from `source/src/CMakeLists.txt`)

| Library | Role |
|---|---|
| `HCore` | H-pipeline orchestrator |
| `HLib` | H runtime foundation (`HEnv`, `HEvent`, `HInit`, module base classes) |
| `HOrders` | Order analytics/summaries/fill-time modules |
| `HTickSeries` | Tick-series read/transform modules |
| `HSecRet` | Return-series generation modules |
| `HModDataOK` | Data quality validation modules |
| `HModMon` | Monitoring modules |
| `MCore` | M-pipeline orchestrator |
| `MFramework` | M runtime foundation (`MEnv`, `MEvent`, `MInitModel`, module base classes) |
| `MSignal` | Signal/sample/index/feature modules |
| `MFitting` | Fitting/backtest/pseudo-trade modules |
| `MFitObj` | Fit object implementations (trees, performance structures) |
| `MUtil` | Shared model/math/util functionality |
| `jl_lib` | Core utilities (`Arg`, `HConfig`, preprocessor, DB helpers, path/date helpers) |
| `jl_mon` | Monitoring comparison utilities |
| `jl_tickData` | Tick data transformation components |
| `gtlib_gui` | ROOT GUI support |
| `gtlib_fitting` | Generic fitting/tree library |

### Present but not in default build graph

| Library dir | Notes |
|---|---|
| `HFitting` | Legacy fitting components |
| `HLearn` | Legacy learning modules |
| `HLearnObj` | Learning object implementations |
| `HNews` | News/ravenpack-related modules |
| `MFutModel` | Futures model module |
| `jl_bin` | Legacy binary data converters |
| `jl_learn` | Legacy learning utilities |

## Executables

`source/bin` has 28 `.cpp` entrypoints. Default CMake target groups build 26 of them; `ReutersAscii2Bin` and `hOrderSumm` exist in source but are not in the default `all_bins` list.

### Main executable groups (from `source/bin/CMakeLists.txt`)

| Group | Targets | Purpose |
|---|---|---|
| `model_bins` | `mx`, `checkParams` | Model pipeline driver and parameter checks |
| `h_bins` | `hf`, `nbbo`, `usTob2Nbbo`, `hDataOK`, `hMon`, `retKR`, `retEU`, `retAsia` | HCore runs + market monitoring/returns |
| `simple_bins` | `tickDataDump`, `compPred`, `compSig`, `db`, `get_idate`, `merge_us_book`, `dataOK`, `tsx_mnx_1sec`, `market_stat` | Utilities, dumps, comparisons, DB/date helpers |
| `root_bins` | `guiTest`, `guiBidAsk`, `bboComp` | ROOT GUI and quote comparison tooling |
| `t_bins` | `testCpp11`, `testHeap`, `mytest`, `testString` | Developer/test utilities |

### Legacy source entrypoints not built by default

| Target source | Status |
|---|---|
| `ReutersAscii2Bin.cpp` | Present in source, excluded from `all_bins` |
| `hOrderSumm.cpp` | Present in source, excluded from `all_bins` |

## Scripts and operations

| Area | Key files | What they do |
|---|---|---|
| Model pipeline orchestration | `scripts/model/pmodel.sh`, `scripts/model/*.conf` | Drive index/sample/fit/analyze/write runs via `mx` |
| Parameter generation | `scripts/param/param.sh`, `scripts/param/*.conf` | Build/write model params and weights |
| Build/deploy helpers | `scripts/gtinstall.sh`, `setup_gt*.bat`, `makerel.bat` | Legacy install/release workflows |
| Monitoring cronjobs | `cronjobs/hstrmon/*`, `cronjobs/webmon/*`, `cronjobs/ordersumm/*` | Web monitoring, alerts, order summary jobs |
| Database access assets | `dbacc/*` | Query definitions and DB project files |

## Market/exchange coverage

Original project coverage (from historical README and tooling) includes US books and many EU/Asia venues, including:

- US: arca, inet, nyse, bats, edgx, edga
- EU: Euronext, LSE, SWX/VTX, MIL, MCE, OSL, CPH, STO, HEX, FWB
- APAC: TSE, KRX, ASX, HKG

Many scripts also operate on compact market codes (examples: `EA`, `EP`, `EL`, `AT`, `AH`, `AS`, `CJ`, `MJ`, `SS`, `UP`, `UQ`, `UN`, `UC`, `UD`).

## Important implementation characteristics

| Characteristic | Impact |
|---|---|
| Hardcoded network/storage paths (`tickC_dir_`, `tickR_dir_`, `tickMon_dir_`) | Environment-specific behavior; requires path adaptation outside original infra |
| Legacy host-specific CMake/install logic | Build/install may need modernization on new hosts |
| Mixed Linux/Windows operational scripts (`.sh` + `.bat`) | Existing ops flows assume specific historical deployment topology |
| Python 2 style cron scripts in places | Some monitoring scripts need porting for modern Python runtimes |
| Archived codebase | Prefer surgical fixes over broad refactors unless intentionally modernizing |

## Quick start patterns

### Run HCore from config

```bash
./build/bin/hf path/to/h_pipeline.conf
```

### Run MCore from config with inline overrides

```bash
./build/bin/mx scripts/model/index_all.conf \
  -a "set model US" \
  -a "set udate 20240131"
```

### Print expanded config interpretation (without executing)

```bash
./build/bin/mx scripts/model/index_all.conf -p -a "set model US"
```

## Notes for maintainers

- Start from `source/src/HCore/HCore.cpp`, `source/src/MCore/MCore.cpp`, and `source/src/jl_lib/HConfig.cpp` to understand execution.
- For model workflows, `scripts/model/pmodel.sh` plus `scripts/model/*_common.conf` define the production-like run templates.
- For data-quality/monitoring workflows, inspect `hDataOK`, `hMon`, `retEU/retAsia/retKR`, and `cronjobs/ordersumm`.
