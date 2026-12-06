# TK data layout and upgrade

The host migrates the former favourites file at the plugin root to xenia/favourites.dat before reading it.

| Case | Environment | Result |
| --- | --- | --- |
| REL-01, local filesystem | Windows x64, MinGW GCC 11.2.0, C++17 | Pass. The shared test ran against this repository's migration header. The fixture checks byte-for-byte copies, preservation of conflicting originals, retry after a blocked destination, two simultaneous loads in one host and persistence of a deleted favourite after relaunch. |
| BLD-02, BLD-03 | Zig 0.16.0, ARM64 Linux, glibc up to 2.36 | Pass. The ARM64 validator and clean archive extraction verified the ELF, the declared binary path and root ROM and bank folders. The validator reported 508 Q-Link geometry warnings. ZIP: TK-XENIA-1.2.0-mpc-sdk-arm64.zip. SHA-256: `ce06991d45c3563c45d1e88ad660a0e5c3bc41d66131f7a989c23f670e4eda4d`. |
| REL-01, OpenMPC installer | Windows, Git Bash, disposable paths and MPC.settings | Pass. Six user data paths, including both favourites locations and the migration marker, had identical SHA-256 after upgrade. The derived SDK ZIP also passed layout checks. |
| REL-01, STA-04 | MPC One Gen 2 application | Blocked. A physical update and project reopen have not been verified for this candidate. |

Reproduce the filesystem check from the MPC workspace, substituting a new, empty fixture path.

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -I mpc-tk-xenia/src test-tk-data-layout.cpp -o tk-data-layout-test.exe
./tk-data-layout-test.exe ./tk-data-layout-fixture
```
