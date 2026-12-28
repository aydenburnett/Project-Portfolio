#!/bin/bash
set -u
umask 027

REPORT_DIR="/opt/cloud-security-lab"
REPORT_FILE="$REPORT_DIR/security-events-$(date +%F_%H-%M-%S).txt"

if [ "$(id -u)" -ne 0 ]; then
    echo "[ERROR] Run this script as root."
    exit 1
fi

mkdir -p "$REPORT_DIR"
chmod 750 "$REPORT_DIR"

section() {
    printf '
============================================================
'
    printf '%s
' "$1"
    printf '============================================================
'
}

search_audit_key() {
    local key="$1"
    local results
    local rule_events
    local activity
    local event_count

    echo "Audit key: $key"

    results=$(ausearch -k "$key" -ts today -i 2>/dev/null || true)

    if [ -z "$results" ] || printf '%s
' "$results" | grep -q '<no matches>'; then
        echo "[INFO] No matching events found today."
        return
    fi

    rule_events=$(printf '%s
' "$results" | grep -E 'op=(add_rule|remove_rule)' || true)

    if [ -n "$rule_events" ]; then
        echo "[INFO] Audit rule management records detected:"
        printf '%s
' "$rule_events" | head -n 6
    else
        echo "[INFO] No audit rule management records found."
    fi

    activity=$(printf '%s
' "$results" |
        grep -E '^type=(SYSCALL|PATH) ' |
        grep -v 'comm=auditctl' || true)

    event_count=$(printf '%s
' "$activity" |
        grep -c '^type=SYSCALL ' || true)

    echo "[INFO] Matching syscall records: $event_count"

    if [ -n "$activity" ]; then
        echo "[REVIEW] Matching activity records (up to 12 lines):"
        printf '%s
' "$activity" | tail -n 12
    else
        echo "[INFO] No matching activity records to display."
    fi
}

{
    echo "AZURE CLOUD SECURITY LAB"
    echo "Linux Security Event Detection Report"
    echo "Generated: $(date --iso-8601=seconds)"
    echo "Hostname: $(hostname)"

    section "1. AUDIT SUBSYSTEM HEALTH"

    if systemctl is-active --quiet auditd; then
        echo "[PASS] auditd service is active."
    else
        echo "[WARN] auditd service is not active."
    fi

    echo
    echo "Audit subsystem status:"
    auditctl -s 2>&1 || true

    section "2. ACCOUNT AND GROUP ACTIVITY"
    search_audit_key identity

    section "3. PRIVILEGE CONFIGURATION ACTIVITY"
    search_audit_key privilege_changes

    section "4. SSH CONFIGURATION ACTIVITY"
    search_audit_key ssh_config

} | tee "$REPORT_FILE"

chmod 640 "$REPORT_FILE"
echo
echo "Report saved to: $REPORT_FILE"
