# INTON progress log

## Current state

The C++17 traffic-network CLI, Python CSV validator, sample scenario, tests, documentation, and GitHub Actions workflow are committed to `main`. The latest CI run (#3) passed on Ubuntu and Windows, including the build, CTest suite, Python tests, sample CSV validation, and CMake install target.

## Completed

- Verified GitHub repository access; connected account has admin, maintain, and push permissions.
- Confirmed `main` is the default branch and recorded initial commit `0d652abbcdd52fc25f38fbb99ece97e7a108fa3f`.
- Created `backup-before-agent` from the original `main` state before modifying project files.
- Inspected starter files, commit history, issues, and pull requests. No open issues or pull requests were found; no workflows existed.
- Confirmed the baseline C++ and Python placeholders only printed initialization messages.
- Implemented directed roads, numeric and identifier validation, CSV ingestion, V/C metrics, congestion reporting, BPR-style travel-time estimates, and Dijkstra route selection.
- Added `demo`, `validate`, `analyze`, and `route` CLI commands.
- Added Python standard-library CSV validation and negative-case tests.
- Added C++ unit checks and CTest CLI smoke/CSV checks.
- Added sample data, README, implementation plan, changelog, `.env.example`, and `.gitignore`.
- Pushed core implementation to `main` in commit `d8856d23de7abef71742ae8870dc9ee8bf3d6397`.
- Pushed documentation in commit `37ee2e1a8ba48ac8f8dc8337f01725c6d0c1e5a5`.
- Pushed CI workflow in commit `68e804a6bb705368fd476b83a8518c0cb8928b47`.
- Corrected CMake and CI interpolation in commit `dcb13afb6ee8dd4a57e99cb7809e1b8a02dcccc2`.
- Refreshed GitHub Actions, added install-target verification, and committed as `0dc0927627d42f558f69927a6aff637bdc2cde01`.
- Local verification: CMake configure/build succeeded; CTest passed 3/3; Python unittest passed 8/8; demo, analyze, route, help, and Python sample validation commands succeeded.
- Remote verification: GitHub Actions run #3 (`51080819496`) completed successfully. Ubuntu and Windows both passed CMake configuration, build, CTest, all 8 Python tests, sample data validation, and CMake install.
- Verified the final `main` tree contains the source, tests, examples, workflow, documentation, and environment template.

## Decisions

- Keep the project dependency-free and C++17-first, matching the existing CMake configuration.
- Treat roads as directed; two-way roads require separate input rows.
- Use a simplified BPR-style static travel-time model and Dijkstra route selection. Document the model and its limitations rather than presenting it as a calibrated forecast.
- Keep the Python helper focused on CSV validation instead of duplicating the routing engine.
- Do not create a hosted deployment or connect to real traffic-control systems because no target, credentials, or validated operational data were supplied.
- Preserve the original state with a backup branch because the available GitHub actions do not expose tag creation. No force push or history rewrite was used.

## Pending / blockers

- The local execution environment cannot resolve `github.com`, so a local fresh clone and local git push were unavailable. GitHub Actions performed a clean checkout and successfully ran the build, tests, CSV check, and install target.
- The available GitHub actions do not expose Git tag or release creation. The `backup-before-agent` branch is preserved, but a backup tag and release tag could not be published.
- No live URL exists: INTON is a local CLI application, not a hosted service.
- Real-time traffic feeds, signal control, and operational deployment are out of scope for this implementation and require verified data, integrations, and safety validation.

## Next steps

1. When a tag-capable GitHub interface is available, optionally create a backup tag at original commit `0d652abbcdd52fc25f38fbb99ece97e7a108fa3f` and a release tag after review.
2. A human operator can perform a local clean-clone README-only check where network access to GitHub is available.
3. Add live data integrations only as a separate, evidence-backed project phase with operational safety requirements.


## Development branch update - 2026-12-28

- Created feat/incident-aware-scenario-engine from the then-current main head without changing main.
- Added scenario domain types, strict scenario CSV loading, road closure/adjustment evaluation, baseline comparison, and the inton compare command.
- Added the synthetic examples/scenarios/peak-hour.csv fixture and scenario unit/CLI tests.
- Added network analytics, congestion-band classification, median/p95 segment travel-time metrics, deterministic bottleneck ranking, and the inton insights command.
- Added analytics unit/CLI tests and expanded CMake test registration.
- Updated CI to run on branch pushes and retain pull-request checks targeting main.
- Branch commits before this status correction: 026884d (scenario feature), 10db3aa (CMake/Actions expression correction), 1627a6c (zero-length route edge case), fae4a62 (network analytics), c3508e2 (architecture/operations/roadmap documentation), c4c814c (CodeQL/Dependabot/security policy), 7bb48f0 (CodeQL expression correction), 0c281b3 (CodeQL v4/manual C++ build), and 587e9e8 (security automation and verified branch-status documentation).
- Remote application validation: GitHub Actions run #10 (52221893532) completed successfully for source commit fae4a62. Ubuntu and Windows both passed CMake configure/build, all seven CTest targets, the eight Python validator tests, sample CSV validation, and the CMake install target.
- The CodeQL workflow was corrected after an initial invalid-expression workflow failure; the final workflow uses CodeQL Action v4. The CI run #21 (52222486917) and CodeQL run #10 (52222486998) for documentation head 587e9e8 were queued when this status note was prepared. The CodeQL workflow uses the supported v4 action; no CodeQL result is claimed as passed.
- No local build was run in this session. The successful GitHub Actions run performed the clean checkout, build, and test workflow.
- Created pull request #2 against main. It is open, mergeable, and unmerged.
- Remote comparison before this status correction showed this branch was nine commits ahead of main and zero commits behind; this status-only commit adds one more commit without changing application code. The main head remains 7eb4776b0705096f5e1b00ca14ad3be8713e83c7.
- A second, independently developed branch `feat/network-resilience-analysis-20261228` has open PR #1. It overlaps with this PR in the scenario module, CMake, CLI, tests, CI, CodeQL, and documentation, and adds topology/resilience analysis. Both branches are preserved; reconcile their overlapping files before merging either proposal.
- No force push, default-branch update, merge, or changes to the backup-before-agent branch were made.
