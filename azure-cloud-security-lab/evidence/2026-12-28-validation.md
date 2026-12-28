# Follow-up validation — December 28, 2026

[Project overview](../README.md) · [Technical implementation](../IMPLEMENTATION.md)

This record transcribes selected command results and Azure portal observations during the December follow-up, with a separate recipient-confirmed email delivery result; it is not a screenshot or a fabricated test. Subscription, directory, workspace identifiers and contact details are omitted. The controlled test ran in the isolated student lab, using the existing VM and monitoring resources only.

## 1. SSH hardening and baseline reporting

The VM started from a deallocated state. At 22:30:59 UTC, before connection testing, the VM returned:

```text
ls: cannot access '/run/sshd': No such file or directory
ssh.socket: active
ssh.service: inactive
```

Four loopback connections were made to the nonexistent username `lab-portfolio-validation`. Credential authentication was disabled in the test client, no real credentials were used, and all four returned `Permission denied (publickey).` After socket activation, the server runtime directory existed and both the socket and service were active.

The direct effective-configuration validation returned:

```text
sshd -t exit: 0
permitrootlogin no
pubkeyauthentication yes
passwordauthentication no
kbdinteractiveauthentication no
x11forwarding no
```

The original baseline invoked `sshd -T` independently for each field and discarded its stderr. After backing up the original script, the reporting logic was updated to evaluate once, retain the diagnostic, check all five settings, and mark unavailable results as errors rather than policy mismatches. The actual SSH configuration, network access policies and firewall were not modified.

The corrected report at 22:32:59 UTC contained:

```text
[PASS] permitrootlogin is no.
[PASS] pubkeyauthentication is yes.
[PASS] passwordauthentication is no.
[PASS] kbdinteractiveauthentication is no.
[PASS] x11forwarding is no.
```

The script and report remained root-owned with modes 750 and 640 respectively; the Bash syntax check passed.

An isolated test of the error branch used a **simulated** command failure (without stopping or modifying SSH). It produced:

```text
[ERROR] Could not evaluate effective SSH configuration.
simulated sshd diagnostic
[INFO] SSH settings were not evaluated; no pass/fail conclusion.
```

The final source export was independently checked against the on-VM SHA-256 digests. See [scripts](../scripts/) for the actual source.

## 2. Controlled security event and centralized log ingestion

The host recorded four pairs of messages over approximately four seconds; the same eight records subsequently appeared in workspace `law-cloud-security-lab` under `Syslog`, all with `Facility = auth`, `SeverityLevel = info`, and `ProcessName = sshd`.

| Time generated (UTC) | Message |
| --- | --- |
| 22:30:59.361 | Invalid user lab-portfolio-validation from 127.0.0.1 port 38526 |
| 22:30:59.518 | Connection closed by invalid user lab-portfolio-validation 127.0.0.1 port 38526 [preauth] |
| 22:31:00.557 | Invalid user lab-portfolio-validation from 127.0.0.1 port 38532 |
| 22:31:00.560 | Connection closed by invalid user lab-portfolio-validation 127.0.0.1 port 38532 [preauth] |
| 22:31:01.711 | Invalid user lab-portfolio-validation from 127.0.0.1 port 38546 |
| 22:31:01.714 | Connection closed by invalid user lab-portfolio-validation 127.0.0.1 port 38546 [preauth] |
| 22:31:02.864 | Invalid user lab-portfolio-validation from 127.0.0.1 port 41862 |
| 22:31:02.867 | Connection closed by invalid user lab-portfolio-validation 127.0.0.1 port 41862 [preauth] |

Azure Monitor Agent was active. The first query run returned no rows before ingestion completed; after the records arrived, the [exact deployed alert query](../queries/deployed-ssh-alert.kql) produced:

| Computer | FailedAttempts |
| --- | ---: |
| vm-linux-security | 8 |

The column counts matching **log records**, not unique attempts. The four invalid-user connections created two records each, both of which matched the deployed rule.

## 3. Alert and action-group execution

The existing rule, `alert-ssh-auth-failures`, was enabled. The live rule configuration showed a five-minute evaluation frequency and five-minute configured window, with one failing period out of one; automatic mitigation disabled. Its deployed KQL uses a 15-minute time filter.

The Azure Monitor alert instance Summary displayed:

| Field | Observed value |
| --- | --- |
| Alert rule | alert-ssh-auth-failures |
| Affected resource | law-cloud-security-lab |
| Severity | 3 — Informational |
| Alert condition | Fired |
| Fired time | December 28, 2026, 4:33 PM CST (22:33 UTC) |
| Query condition | Crossed threshold of 0 and reached 1 (matching result row) |

The same alert instance's History displayed both:

- **Alert fired** — 4:33 PM CST.
- **Action group triggered** — 4:33 PM CST, `ag-cloud-security-alerts`, configured by the alert rule.

The action group contains one configured email action. Azure's alert history verifies its trigger. Separately, the lab owner confirmed receipt of the resulting email notification after the controlled test. This confirmation establishes recipient-side delivery rather than inferring delivery from action-group initiation alone. Email contents, address, message headers and exact receipt time are not included.

**Validation outcome: PASS — controlled event, local and centralized logs, threshold detection, alert firing, action-group execution and email delivery all verified.**

## 4. Cleanup and cost control

No new Azure resources, inbound rules or public exposure were introduced. Following validation, the VM was stopped through the portal, and its Overview reported **Stopped (deallocated)**. The alert, action group, network and SSH settings were unchanged. Storage and other infrastructure can still incur charges.
