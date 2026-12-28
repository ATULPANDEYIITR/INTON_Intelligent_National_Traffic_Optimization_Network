# Security policy

## Scope

INTON is currently a local C++17 command-line tool and Python CSV validator for static road-network analysis. It does not operate traffic signals, connect to roadside equipment, expose a hosted service, or hold production traffic credentials.

## Supported code

Security fixes are targeted at the latest code on the default branch. Development branches are not supported release lines.

## Reporting a vulnerability

Please do not publish credentials, exploit instructions for a live system, or sensitive personal data in a public issue or pull request.

Use GitHub's private vulnerability reporting feature for this repository when it is enabled. Otherwise, contact the repository maintainer through the GitHub profile and request a private channel before sharing technical details.

Include the affected commit, relevant file or component, impact, and a minimal reproducible description. Do not include real traffic-control endpoints or operational access details.

## Automated checks

The repository uses GitHub Actions for cross-platform build and test validation. CodeQL static analysis is configured for C++ and Python on branch pushes, pull requests targeting the default branch, and a weekly schedule. Dependabot checks GitHub Actions workflow dependencies weekly.

## Operational warning

The bundled traffic network and scenario data are synthetic. The BPR-style travel-time model and congestion bands are not calibrated for operational traffic management. Do not use this repository as a live traffic-control or emergency-response system without independent engineering, validation, and safety review.
