# Azure Cloud Security Lab

**Ayden Burnett · Cyber Operations · Independent hands-on lab · October–December 2026**

**Project status: Completed — end-to-end validation passed.**

I built a small Azure environment to practice securing cloud infrastructure and monitoring a Linux workload from deployment through detection. My goal was to apply defense-in-depth, reduce unnecessary exposure, and prove that a controlled security-relevant event could be captured locally and investigated in the cloud.

**Technologies:** Microsoft Azure, Ubuntu Server 24.04 LTS, Azure Virtual Network, Network Security Groups, OpenSSH, UFW, AppArmor, auditd, Bash, Azure Monitor Agent, Log Analytics, Kusto Query Language (KQL).

## Results at a glance

| Security objective | Outcome |
| --- | --- |
| Reduce network exposure | Workload VM deployed without a public IP or public inbound ports; subnet NSG and host firewall applied. |
| Harden Linux | UFW deny-inbound/allow-outbound; public-key SSH enabled, root/password/keyboard-interactive login and X11 forwarding disabled in the verified effective configuration. AppArmor and automatic updates active. |
| Monitor sensitive changes | Seven persistent audit watches across identity, privilege, and SSH configuration paths; controlled file-change events captured. |
| Automate host inspection | Created two Bash reporting scripts with timestamped outputs, restricted permissions, and security checks. Reproduced and corrected an SSH reporting gap; all five SSH checks subsequently passed, with explicit diagnostic handling for unavailable settings. |
| Centralize telemetry | Azure Monitor Agent and Data Collection Rule connected to Log Analytics; eight informational SSH records from four controlled loopback connections verified in the workspace during December validation. |
| Build detection and alerting | Deployed query returned eight matching records; Azure recorded the severity-3 alert firing and action-group trigger, and I confirmed receipt of the email notification. |

## Architecture

```mermaid
flowchart TB
    Admin["Azure portal / Run Command"] 
    subgraph VNET["North Central US · vnet-cloud-security-lab · 10.20.0.0/16"]
        direction TB
        MGMT["Management subnet · 10.20.1.0/24<br/>nsg-management · reserved for admin workloads"]
        subgraph Workloads["Workloads subnet · 10.20.2.0/24 · nsg-workloads"]
            VM["vm-linux-security · Ubuntu 24.04 LTS<br/>No public IP or public inbound ports"]
            Host["UFW · OpenSSH · AppArmor · updates"]
            Audit["auditd · local Bash reports"]
            Syslog["Linux syslog / SSH authentication"]
            AMA["Azure Monitor Agent"]
            VM --- Host
            VM --- Audit
            VM --- Syslog
            Syslog --> AMA
        end
    end
    Admin --> VM
    AMA --> DCR["dcr-linux-security-lab"]
    DCR --> LAW["law-cloud-security-lab<br/>Syslog table"]
    LAW --> Detection["KQL · repeated failures"]
    Detection --> Alert["alert-ssh-auth-failures"]
    Alert -->|action group triggered; email received| Email["ag-cloud-security-alerts · email"]
```

Local audit records were investigated on the VM; the cloud collection path shown here is **Linux Syslog**, not a claim that raw auditd records were centralized. The management subnet was reserved for future administration resources; no bastion or management VM was deployed in this phase.

## 1. Cloud infrastructure and network segmentation

- Organized resources in `rg-cloud-security-lab`; resolved a student-subscription region policy violation by deploying in **North Central US**.
- Designed two subnets inside a private RFC 1918 address range and assigned separate management and workload NSGs.
- Deployed a cost-conscious Ubuntu VM with no public IP, no public inbound ports, SSH public-key authentication and a Standard SSD. Used Azure Run Command for administration instead of exposing SSH to the internet.
- Configured a $10 monthly budget with actual/forecast cost alerts. Budget alerts are monitoring controls, not hard spending limits.

![VM networking with no public IP and the existing workload subnet NSG](evidence/03-vm-network-isolation.png)

*Evidence: VM networking configuration shows the workload subnet association, its NSG, and no public IP.*

## 2. Linux hardening and validation

I installed and verified system administration/security tools, patched Ubuntu, and checked whether changes affected connectivity. I used UFW in addition to Azure's network controls, configured OpenSSH through a drop-in, and verified settings before relying on them. I also investigated why port 22 was listening when the SSH service appeared inactive: Ubuntu was using systemd socket activation.

![Effective SSH hardening configuration and systemd listener](evidence/05-ssh-hardening.png)

*Evidence: OpenSSH reported public-key authentication enabled and root login, password authentication, keyboard-interactive authentication, and X11 forwarding disabled. The listener is not evidence of internet reachability.*

[Firewall and outbound HTTPS validation](evidence/04-ufw-and-https.png) · [Patch and AppArmor verification](evidence/06-patching-and-apparmor.png)

**December follow-up:** After boot, `/run/sshd` was absent while `ssh.socket` was active and `ssh.service` inactive. Four controlled loopback connections activated the service, and `sshd -t` succeeded. All five effective settings matched the hardening policy. I updated the baseline reporter to capture a single effective-configuration check, distinguish missing values or command errors from actual mismatches, and explicitly report the missing runtime directory when applicable. The updated script passed all five checks; an isolated simulated command failure produced an explicit diagnostic, not a false pass or policy failure. No SSH or network access policy was changed.

## 3. Host auditing and security reporting

I configured persistent auditd file watches for account files, sudo configuration, and OpenSSH configuration. Rather than alter live credentials or account files, I generated a harmless audit marker, changed temporary files, and created a comment-only SSH configuration test file in the lab. I searched the event logs, checked audit health, and removed the test artifacts.

![Seven active audit rules](evidence/07-active-audit-rules.png)

I also created two Bash scripts on the VM, now exported as actual source files:

- [`security-baseline.sh`](scripts/security-baseline.sh) — a read-only check of OS, UFW, SSH, AppArmor, unattended upgrades, audit health, and listening sockets.
- [`security-event-check.sh`](scripts/security-event-check.sh) — checks audit health and summarizes identity, privilege-change, and SSH-configuration activity.

![Event detection summary showing four matching SSH configuration syscall records](evidence/13-event-detection-summary.png)

*Evidence: the controlled SSH configuration test produced four matching syscall records. These are audit records, not four distinct attacks.*

[Raw SSH file-change event](evidence/08-ssh-config-audit-event.png) · [Script syntax and permissions](evidence/12-baseline-script-validation.png)

## 4. Cloud monitoring and SSH detection

I configured a Linux Syslog Data Collection Rule (DCR), associated it with the VM, and verified successful Azure Monitor Agent provisioning. An initial Warning-level collection threshold did not expose the informational authentication records needed for SSH investigation. After changing the authentication facilities to Info, I generated a controlled invalid-user SSH attempt locally and observed the resulting authentication records in Log Analytics.

![Log Analytics showing two informational sshd authentication records from a controlled loopback attempt](evidence/18-ssh-authentication-telemetry.png)

*Evidence: two records from `sshd`, with facility `auth` and severity `info`, including `Invalid user lab-nonexistent` from loopback (127.0.0.1). This verified the telemetry path, not a real intrusion.*

I developed an exploratory KQL query that groups suspicious SSH messages by computer and fixed 15-minute buckets. The deployed severity-3 alert instead uses a sliding 15-minute query filter, evaluates every five minutes, and triggers when at least one computer has three or more matching records.

### End-to-end validation · December 28, 2026

| Stage | Observed result |
| --- | --- |
| Controlled event | Four SSH connections to loopback using a nonexistent username; no credentials supplied, all rejected. |
| Host and cloud telemetry | Eight authentication records: four invalid-user messages and four corresponding connection closures. |
| Deployed KQL | One matching computer, `FailedAttempts = 8` (records, not unique login attempts). |
| Azure Monitor | **Fired** at 4:33 PM CST (22:33 UTC); actual query result row count 1, threshold 0. |
| Notification action | Alert history recorded **Action group triggered** for the configured email action group; I confirmed that the alert notification arrived in my inbox. |

**End-to-end validation: passed.** All intended lab validation tasks are complete, from controlled SSH events through cloud detection, alert firing, and confirmed notification receipt.

The VM was returned to **Stopped (deallocated)** after testing. No public IP, inbound rule, or new resource was created.

[Deployed alert KQL](queries/deployed-ssh-alert.kql) · [Original exploratory KQL](queries/repeated-ssh-failures.kql) · [December validation evidence](evidence/2026-12-28-validation.md) · [Original alert configuration](evidence/19-alert-rule-redacted.png)

## What I learned

- **Defense in depth:** subnet NSGs and UFW are complementary; having a listening service is different from permitting external access.
- **Validation matters:** system status, effective configuration, and observed log records are more useful than assuming a portal setting worked.
- **Telemetry tuning:** log severity filtering can hide meaningful authentication events. Operational errors are not automatically security incidents.
- **Troubleshooting:** Azure region restrictions, systemd socket activation, audit watch cleanup, and missing SSH reporting fields each required checking the evidence rather than guessing.
- **Detection engineering:** a query, fired alert, triggered action group, and confirmed inbox receipt are distinct evidence layers. Four connection attempts can produce eight log records; production detection would require further false-positive tuning.

## Project artifacts

- [Technical implementation and validation notes](IMPLEMENTATION.md) — resource inventory, controls, completed validation, troubleshooting and future enhancements.
- [Evidence index](evidence/README.md) — 19 curated historical screenshots and a December validation transcript.
- [Live Bash source](scripts/) — exported baseline and event-check scripts, with matching SHA-256 hashes.
- [Audit policy](configuration/audit.rules) — documented watch rules transcribed from the lab.
- [SSH hardening reference](configuration/sshd-hardening-reference.conf) — documented effective settings, not an exported live drop-in.
- [KQL query set](queries/) — daemon triage, individual SSH event investigation, exploratory threshold detection, and the exact deployed alert query.

The lab was performed in an owned, isolated student environment. Screenshots are historical evidence; this repository does not represent a live production environment. Account identifiers and unnecessary screenshots were excluded or redacted. No credentials or private keys are included.
