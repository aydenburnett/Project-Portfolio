#!/usr/bin/env bash

# Azure Cloud Security Lab
# Read-only Linux security baseline

set -u
umask 027

REPORT_DIR="/opt/cloud-security-lab"
TIMESTAMP=$(date '+%Y-%m-%d_%H-%M-%S')
REPORT_FILE="$REPORT_DIR/baseline-$TIMESTAMP.txt"

section() {
    echo
    echo "========================================"
    echo "$1"
    echo "========================================"
}

check_ssh_setting() {
    local setting="$1"
    local expected="$2"
    local actual

    actual=$(printf '%s\n' "$ssh_effective" | awk -v key="$setting" '$1 == key {print $2; exit}')

    if [ "$actual" = "$expected" ]; then
        echo "[PASS] $setting is $expected."
    elif [ -z "$actual" ]; then
        echo "[ERROR] $setting not reported by sshd; expected $expected."
    else
        echo "[FAIL] $setting is $actual; expected $expected."
    fi
}

{
    echo "AZURE CLOUD SECURITY LAB"
    echo "Linux Security Baseline Report"
    echo "Generated: $(date --iso-8601=seconds)"
    echo "Hostname: $(hostname)"

    section "1. OPERATING SYSTEM"
    grep -E '^(PRETTY_NAME|VERSION_ID)=' /etc/os-release

    section "2. FIREWALL STATUS"
    if ufw status | grep -q "Status: active"; then
        echo "[PASS] UFW firewall is active."
    else
        echo "[FAIL] UFW firewall is not active."
    fi

    ufw status verbose

    section "3. SSH HARDENING"
    # Evaluate once and retain diagnostic output on failure.
    if ssh_effective=$(/usr/sbin/sshd -T 2>&1); then
        check_ssh_setting permitrootlogin no
        check_ssh_setting pubkeyauthentication yes
        check_ssh_setting passwordauthentication no
        check_ssh_setting kbdinteractiveauthentication no
        check_ssh_setting x11forwarding no
    else
        echo "[ERROR] Could not evaluate effective SSH configuration."
        printf '%s\n' "$ssh_effective"
        if [ ! -d /run/sshd ]; then
            echo "[INFO] /run/sshd is absent; retry after socket activation starts ssh.service."
        fi
        echo "[INFO] SSH settings were not evaluated; no pass/fail conclusion."
    fi

    section "4. APPARMOR STATUS"

    if systemctl is-active --quiet apparmor; then
        echo "[PASS] AppArmor service is active."
    else
        echo "[FAIL] AppArmor service is not active."
    fi

    if [ -r /sys/module/apparmor/parameters/enabled ] &&
       grep -qi "^Y" /sys/module/apparmor/parameters/enabled; then
        echo "[PASS] AppArmor is enabled in the kernel."
    else
        echo "[FAIL] AppArmor kernel status could not be confirmed as enabled."
    fi


    section "5. AUTOMATIC SECURITY UPDATES"

    if systemctl is-enabled --quiet unattended-upgrades; then
        echo "[PASS] Unattended upgrades service is enabled."
    else
        echo "[FAIL] Unattended upgrades service is not enabled."
    fi

    if systemctl is-active --quiet unattended-upgrades; then
        echo "[PASS] Unattended upgrades service is active."
    else
        echo "[FAIL] Unattended upgrades service is not active."
    fi

    if grep -q 'APT::Periodic::Update-Package-Lists "1";' /etc/apt/apt.conf.d/20auto-upgrades &&
       grep -q 'APT::Periodic::Unattended-Upgrade "1";' /etc/apt/apt.conf.d/20auto-upgrades; then
        echo "[PASS] Automatic package-list updates and unattended upgrades are configured."
    else
        echo "[FAIL] Automatic update configuration needs review."
    fi

    section "6. AUDIT MONITORING"

    if systemctl is-enabled --quiet auditd && systemctl is-active --quiet auditd; then
        echo "[PASS] Audit service is enabled and active."
    else
        echo "[FAIL] Audit service is not enabled and active."
    fi

    AUDIT_STATUS=$(auditctl -s 2>/dev/null)
    AUDIT_ENABLED=$(printf "%s
" "$AUDIT_STATUS" | awk '$1 == "enabled" {print $2}')
    AUDIT_LOST=$(printf "%s
" "$AUDIT_STATUS" | awk '$1 == "lost" {print $2}')
    AUDIT_BACKLOG=$(printf "%s
" "$AUDIT_STATUS" | awk '$1 == "backlog" {print $2}')

    if [ "$AUDIT_ENABLED" = "1" ]; then
        echo "[PASS] Kernel auditing is enabled."
    else
        echo "[FAIL] Kernel auditing is not enabled or status is unavailable."
    fi

    if [ "$AUDIT_LOST" = "0" ]; then
        echo "[PASS] Lost audit events: 0."
    else
        echo "[WARN] Lost audit events: ${AUDIT_LOST:-unknown}."
    fi

    if [ "$AUDIT_BACKLOG" = "0" ]; then
        echo "[PASS] Audit backlog is empty."
    else
        echo "[WARN] Audit backlog: ${AUDIT_BACKLOG:-unknown}."
    fi

    RULES=$(auditctl -l 2>/dev/null)
    for KEY in identity privilege_changes ssh_config; do
        if printf "%s
" "$RULES" | grep -q -- "-k $KEY"; then
            echo "[PASS] Audit rules for $KEY are loaded."
        else
            echo "[FAIL] No loaded audit rule found for $KEY."
        fi
    done

    section "7. LISTENING NETWORK SOCKETS"
    if command -v ss >/dev/null 2>&1; then
        echo "Listening TCP and UDP sockets:"
        ss -lntup
        echo
        echo "Note: Process details may be limited for non-root users."
    else
        echo "[WARN] The ss command is unavailable."
    fi

} | tee "$REPORT_FILE"

echo
chmod 640 "$REPORT_FILE"
echo "Report saved to: $REPORT_FILE"
