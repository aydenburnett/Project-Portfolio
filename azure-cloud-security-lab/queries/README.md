# Log Analytics detection queries

Run these against the lab Log Analytics workspace's `Syslog` table. Historical lab artifacts and reference queries are distinguished from the exact deployed alert query, which was read from the live rule and executed during the December follow-up.

| Query | Purpose | Provenance |
| --- | --- | --- |
| [daemon-triage.kql](daemon-triage.kql) | Group daemon events for operational troubleshooting. | Transcribed from the screenshot; two groups of service warnings/errors were visible. |
| [ssh-event-investigation.kql](ssh-event-investigation.kql) | Investigate individual SSH authentication records with relevant fields. | Reference reconstruction; the lab screenshot shows two matching Info records from a controlled invalid-user session. |
| [repeated-ssh-failures.kql](repeated-ssh-failures.kql) | Flag 15-minute buckets with three or more matching SSH log messages per computer. | Original exploratory lab query; no bucket met the threshold in the original observed test. |
| [deployed-ssh-alert.kql](deployed-ssh-alert.kql) | Flag the lab computer when at least three matching SSH records occur in the sliding 15-minute query filter. | Exact query from the live rule, verified December 28, 2026; one result row with eight matching records. |

The `FailedAttempts` field in the threshold query counts log records, not necessarily unique login attempts. Use care when interpreting results. The alert condition was configured as query rows > 0. On December 28, the deployed query returned one row; the rule fired and the configured action group was triggered. The lab owner subsequently confirmed receipt of the alert email, completing end-to-end validation. See [validation evidence](../evidence/2026-12-28-validation.md).
