# Curated evidence

[Back to project](../README.md) · [Validation matrix](../IMPLEMENTATION.md)

The original archive contained 106 numbered screenshots. Nineteen were selected to show the architecture, controls, validation, and unresolved findings without burdening the reader with duplicate portal steps. Unnecessary or privacy-sensitive captures were omitted. Figure 19 has a permanently masked subscription identifier; the other selected screenshots retain their original image content.

| Figure | Screenshot | What it demonstrates | Original |
| --- | --- | --- | --- |
| 01 | [VNet address plan](01-vnet-address-plan.png) | /16 address space, two /24 subnets. | 8 |
| 02 | [VM configuration](02-vm-configuration.png) | Ubuntu, VM size, key authentication, no public inbound ports. | 22 |
| 03 | [VM network isolation](03-vm-network-isolation.png) | Workload-subnet NSG association and no public IP. | 20 |
| 04 | [UFW and HTTPS](04-ufw-and-https.png) | Firewall active with deny-in/allow-out defaults and outbound HTTPS success. | 40 |
| 05 | [SSH hardening](05-ssh-hardening.png) | Verified effective root, password, keyboard-interactive and X11 policy; public keys enabled. | 54 |
| 06 | [Patching and AppArmor](06-patching-and-apparmor.png) | Ubuntu patch verification, no reboot required, active host protections. | 57 |
| 07 | [Active audit rules](07-active-audit-rules.png) | Seven watches across identity, privilege and SSH settings. | 45 |
| 08 | [SSH configuration audit event](08-ssh-config-audit-event.png) | Controlled test-file creation recorded under `ssh_config`, audit health clear. | 67 |
| 09 | [Audit test cleanup](09-audit-cleanup.png) | Temporary watch and files removed, permanent identity rules retained. | 73 |
| 10 | [Baseline report](10-baseline-report.png) | Earlier automated UFW, SSH and AppArmor checks passed. | 82 |
| 11 | [Baseline SSH reporting gap](11-baseline-ssh-reporting-gap.png) | Later run could not report three SSH values; other checks passed. | 87 |
| 12 | [Baseline script validation](12-baseline-script-validation.png) | Seven sections, syntax exit code 0, restricted script/report permissions. | 90 |
| 13 | [Event detection summary](13-event-detection-summary.png) | Four SSH audit syscall records after a controlled test; auditd active. | 95 |
| 14 | [DCR configuration](14-dcr-configuration.png) | Linux Syslog source and Log Analytics destination. | 100 |
| 15 | [DCR association](15-dcr-association.png) | VM resource linked with initial checks passed. | 101 |
| 16 | [Monitor Agent](16-monitor-agent.png) | Successful AzureMonitorLinuxAgent provisioning. | 102 |
| 17 | [Daemon log triage](17-daemon-log-triage.png) | Two groups of operational service-failure records via KQL. | 103 |
| 18 | [SSH authentication telemetry](18-ssh-authentication-telemetry.png) | Two controlled Info-level auth messages collected in the cloud. | 104 |
| 19 | [Log alert rule (redacted)](19-alert-rule-redacted.png) | Deployed severity-3 alert, workspace scope, row-count condition and attached email action group (configuration-time evidence; delivery confirmed in December follow-up). | 106 |

## December 28, 2026 validation

[Live validation transcript](2026-12-28-validation.md) records the direct SSH check, reporting fix, cloud log results, threshold firing, action-group trigger, recipient-confirmed notification receipt and final VM power state. It is a text transcription of live results, not an additional screenshot. The simulated error-path test is explicitly labeled; the actual SSH connections, logs, alert and action-group trigger were observed in Azure; the lab owner confirmed inbox receipt separately.

All historical screenshot timestamps are shown as captured. Private source screenshots and account details are intentionally not included in the repository.
