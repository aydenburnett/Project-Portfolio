# Linux security reporting scripts

These are the actual source files exported from `vm-linux-security` on December 28, 2026, not reconstructed examples.

- [security-baseline.sh](security-baseline.sh): seven-section host security baseline. The SSH check was revised to evaluate effective configuration once, capture the diagnostic on failure, and distinguish a mismatch from an unavailable result.
- [security-event-check.sh](security-event-check.sh): audit health and categorized activity reporting.

## Run on the existing Ubuntu lab VM

The scripts assume the lab's existing tools and directory are configured. Review the source and run with appropriate privileges. Reports are written to `/opt/cloud-security-lab`, not collected in the repository; they can contain host details. The event-check script ensures the report directory is mode 750; both scripts set report files to 640.

```bash
sudo bash /opt/cloud-security-lab/security-baseline.sh
sudo bash /opt/cloud-security-lab/security-event-check.sh
```

On boot, if `ssh.socket` is active but `ssh.service` has not started and `/run/sshd` is absent, the baseline may report SSH as not evaluable. Retry after the existing SSH socket activates the service. No firewall rule or SSH policy needs to be relaxed for local validation.

## Source integrity

The following SHA-256 values were reported on the VM and matched the exported files. Both scripts passed `bash -n`.

```text
2e7093283db8b9dcf8e0b699df9155dbe5b5ac103a0552f218b5af19377dcdf2  security-baseline.sh
a2af4e39a84dc1d5023f6e2c8b1a2a7c9c79cec4309322b7144bc781f14b0ce3  security-event-check.sh
```

[Validation results](../evidence/2026-12-28-validation.md)
