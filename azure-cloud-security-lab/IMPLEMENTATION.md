# Technical implementation & validation

[Back to project](README.md) · [Validation evidence](evidence/README.md)

**Validation status: Complete.** All intended lab validation tasks passed, including recipient-confirmed email notification delivery.

## Resource inventory

| Component | Configuration |
| --- | --- |
| Subscription | Azure for Students |
| Resource group | `rg-cloud-security-lab` |
| Deployment region | North Central US; changed from Central US after a region policy rejection |
| Virtual network | `vnet-cloud-security-lab`, 10.20.0.0/16 |
| Management subnet | `snet-management`, 10.20.1.0/24, `nsg-management` |
| Workload subnet | `snet-workloads`, 10.20.2.0/24, `nsg-workloads` |
| Compute | `vm-linux-security`, Ubuntu Server 24.04 LTS x64, Standard_B2ats_v2 (2 vCPUs, 1 GiB RAM), Standard SSD |
| Network exposure | No public IP, no public inbound ports, no separate NIC NSG; existing workload subnet NSG |
| Management | Azure VM Run Command; SSH public-key authentication configured for a non-root administrative account |
| Log Analytics workspace | `law-cloud-security-lab` |
| DCR | `dcr-linux-security-lab`, agent-based Linux Syslog collection |
| Agent | AzureMonitorLinuxAgent; provisioning succeeded |
| Log-search alert | `alert-ssh-auth-failures`, severity 3 (Informational), range condition: query rows > 0, enabled; five-minute evaluation and window; one failing period out of one; automatic mitigation disabled |
| Action group | `ag-cloud-security-alerts`, one email action |
| Budget | $10 per month; actual-spend thresholds 50%, 80%, 100%; forecast threshold 80% |

The management subnet was prepared for future use, not populated by a management VM. The NSGs initially used Azure defaults (including DenyAllInBound after the Azure VNet and load-balancer allow rules). I did not configure Azure Bastion, Azure Firewall, or an internet-facing SSH rule. The screenshots include several creation/review screens; successful later VM command output and telemetry establish the workload was operating. December 28 follow-up verified the running VM, alert rule configuration, and post-test deallocated state. No ongoing billing amount is asserted here.

## Host security controls

| Control | Intent / recorded configuration |
| --- | --- |
| OS maintenance | Installed updates, rebooted when required, verified no remaining reboot requirement; Ubuntu 24.04.5 LTS in later screenshots. |
| Host firewall (UFW) | Enabled at boot; default deny incoming, allow outgoing; logging low; verified HTTPS 200 OK after enabling. |
| SSH | `PermitRootLogin no`, `PubkeyAuthentication yes`, `PasswordAuthentication no`, `KbdInteractiveAuthentication no`, `X11Forwarding no` confirmed in effective output. Configured using a dedicated drop-in. |
| AppArmor | Verified service active and kernel enabled. |
| Automatic updates | Verified unattended-upgrades active/enabled and periodic package-list/upgrade configuration. |
| Security tools | Installed nmap, tcpdump, net-tools, jq, unattended-upgrades, auditd, audispd-plugins, UFW, curl and DNS utilities. |
| Auditd | Enabled persistent write/attribute watches; categorized events with `identity`, `privilege_changes` and `ssh_config` keys. |

### Audit policy

See [audit.rules](configuration/audit.rules) for the documented rules. They watch these seven paths for write and attribute changes:

- Identity: `/etc/passwd`, `/etc/shadow`, `/etc/group`
- Privilege: `/etc/sudoers`, `/etc/sudoers.d`
- SSH configuration: `/etc/ssh/sshd_config`, `/etc/ssh/sshd_config.d`

I used `auditctl` to inspect status/active rules and `ausearch` to retrieve relevant events by key. Verification included event type, path, actor and syscall outcome rather than relying on the presence of a rule alone.

### Reporting scripts

Both scripts were built and run on the Ubuntu VM. On December 28, 2026 the actual source files were exported and matched to the SHA-256 digests reported by the VM. See [scripts](scripts/) for source and usage.

| Script | Observed behavior |
| --- | --- |
| `security-baseline.sh` | Generates a timestamped report in `/opt/cloud-security-lab` with seven sections: OS, firewall, SSH, AppArmor, updates, audit monitoring and listening sockets. |
| `security-event-check.sh` | Checks audit health, searches `identity`, `privilege_changes` and `ssh_config` keys, summarizes matching syscall records and saves a security-event report. |

For the baseline script, the directory and executable were root-owned with mode 750, and reports were restricted to root ownership with mode 640. The final baseline script syntax check returned exit code 0. An earlier report successfully showed all three SSH checks passing; a later report returned “not reported” for each of them. That is a check failure, not evidence the SSH controls were definitely disabled. On December 28, a direct recheck confirmed the five intended settings. The original reporter suppressed errors and invoked `sshd -T` once per setting. It now checks once, retains errors, differentiates `[ERROR]` (not evaluable) from `[FAIL]` (observed mismatch), and checks all five hardening settings. Report syntax, permissions, five passes, and a synthetic failure branch were verified. The prior version remains backed up on the VM.

## Validation matrix

Original results below come from the lab captures and contemporaneous write-up; December results were observed directly in Azure Run Command, Log Analytics and Azure Monitor.

| Test | Observed outcome | Evidence |
| --- | --- | --- |
| Segmented network design | Two /24 subnets in a /16 VNet; workload subnet already associated with its NSG during VM creation. | [Address plan](evidence/01-vnet-address-plan.png), [VM networking](evidence/03-vm-network-isolation.png) |
| Host firewall and egress | UFW active; incoming denied by default, outgoing allowed; HTTPS response 200 OK. | [Verification](evidence/04-ufw-and-https.png) |
| SSH effective configuration | Settings matched hardening intent, then an earlier report failed to report three fields. December: five settings directly verified, baseline corrected and all five passed; synthetic error branch handled separately. | [Earlier settings](evidence/05-ssh-hardening.png), [historical gap](evidence/11-baseline-ssh-reporting-gap.png), [follow-up](evidence/2026-12-28-validation.md) |
| Patching / host protections | No reboot required after updates; AppArmor and automatic update service active. | [Health check](evidence/06-patching-and-apparmor.png) |
| Persistent audit watches | Seven rules loaded with expected keys. | [Active rules](evidence/07-active-audit-rules.png) |
| Controlled file modification | Audit captured a harmless SSH test file creation with successful `openat`, actor root and key `ssh_config`. | [Audit event](evidence/08-ssh-config-audit-event.png) |
| Cleanup and service health | Temporary identity test watch removed and artifacts cleaned; persistent identity/privilege rules remained; lost events and backlog = 0 at check time. | [Cleanup](evidence/09-audit-cleanup.png) |
| Script syntax and restricted permissions | Seven report sections, syntax exit code 0, baseline script mode 750 and report mode 640. | [Validation](evidence/12-baseline-script-validation.png) |
| Event detection script | Four SSH-configuration syscall records; zero recent matching identity/privilege records in the same summary. | [Event summary](evidence/13-event-detection-summary.png) |
| DCR and agent | VM association passed initial checks; extension provisioning succeeded. | [DCR](evidence/15-dcr-association.png), [agent](evidence/16-monitor-agent.png) |
| Operational event triage | Query returned daemon warning/error about a firmware refresh service; classified as operational rather than evidence of attack. | [Daemon query](evidence/17-daemon-log-triage.png) |
| Controlled SSH authentication | Two Info-level `auth` records in the original lab; December follow-up collected all eight records from four loopback connections. | [Historical SSH logs](evidence/18-ssh-authentication-telemetry.png), [follow-up](evidence/2026-12-28-validation.md) |
| Repeated-failure detection | Original exploratory query returned no qualifying bucket; exact deployed query returned one row with eight matching records in December. | [Original query](queries/repeated-ssh-failures.kql), [deployed query](queries/deployed-ssh-alert.kql) |
| Alert and email action group | Rule fired December 28 at 4:33 PM CST; result row count 1 > 0. Alert history confirmed the action group was triggered; the lab owner confirmed receipt of the actual email notification. | [Original configuration](evidence/19-alert-rule-redacted.png), [follow-up](evidence/2026-12-28-validation.md) |

## Troubleshooting decisions

**1. Azure policy denied deployment.** I checked the student subscription's permitted locations and redeployed the VNet in North Central US, instead of repeatedly changing network settings.

**2. SSH service appeared inactive but port 22 was listening.** I inspected the socket and service separately and identified systemd socket activation. I initially encountered a missing `/run/sshd` directory, created it for direct validation, and checked the effective settings. A later report again failed to return settings. December follow-up reproduced the missing runtime directory with `ssh.socket` active and `ssh.service` inactive. Local connections activated the service and created the runtime directory; `sshd -t` succeeded. The script suppressed the diagnostic from `sshd -T`; its revised reporting distinguishes unavailability from noncompliance. This is a plausible explanation for the earlier historical gap, not proof of the earlier VM state.

**3. Temporary audit rule cleanup reported an error.** After checking the actual rules, I removed the matching rule more precisely and confirmed temporary artifacts were removed, permanent rules retained, and audit backlog/loss remained zero.

**4. SSH log searches initially returned no authentication records.** I checked the DCR, VM association, agent, log facilities and severity. The initial Warning threshold could exclude Info authentication events. After changing auth/authpriv collection to Info, the controlled SSH event appeared in Log Analytics.

**5. Azure alert test did not provide useful error details.** The last original screenshot proves configuration only. December controlled local connections caused an actual threshold-triggered alert; the alert history confirms the action group ran. The notification reaching the inbox was checked separately and confirmed by the lab owner.

## Detection design and validation outcome

The [original repeated-failure query](queries/repeated-ssh-failures.kql) searches 24 hours of Syslog and groups by computer and fixed 15-minute buckets. The [exact deployed query](queries/deployed-ssh-alert.kql), read from the rule on December 28, filters to a sliding 15-minute window and the lab VM, groups by computer and retains computers with three or more matching records. The alert uses a five-minute evaluation frequency, five-minute configured window, condition count > 0, one failing period out of one, severity 3, and automatic mitigation disabled. No alert configuration change was made in the follow-up.

Limitations:

- Multiple log messages can represent one authentication session, so the query's count is a heuristic for suspicious records, not a count of unique attempts.
- Fixed time buckets in the exploratory query can split an incident across boundaries; the deployed query uses a sliding time filter. The December result counted eight messages for four connections, illustrating potential duplicate-session counts.
- In a multi-host environment, the detection should be scoped to intended computers and tuned based on observed legitimate and suspicious events.
- The original screenshot does not show the full query; the exact deployed query is now saved separately. Alert history proves the action group was triggered; the lab owner's receipt confirmation separately establishes that the email arrived. No email contents, address, headers or delivery timestamp are published.

### Future enhancements (outside the completed lab scope)

The intended end-to-end validation is complete. The following enhancements are optional next steps, not outstanding requirements.
- Improve detection fidelity by correlating messages belonging to unique SSH sessions and tuning threshold/notification behavior before using a similar alert in production.
- Add repeatable infrastructure-as-code templates as a future enhancement.

Both reporting scripts and direct evidence of the December validation are in this repository. The temporary VM runtime ended with Azure reporting **Stopped (deallocated)**; storage and other infrastructure resources may still incur charges.
