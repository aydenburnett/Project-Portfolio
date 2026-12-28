# Ayden Burnett | Cybersecurity Portfolio

**Cyber Operations student at Dakota State University · Seeking a Summer 2027 cybersecurity internship**

[LinkedIn](https://www.linkedin.com/in/ayden-burnett-377b323b1) | [GitHub profile](https://github.com/aydenburnett)

## About me

I'm a junior pursuing a Bachelor of Applied Science in Cyber Operations at Dakota State University, with an Associate of Applied Science in Cybersecurity and Defense from College of DuPage. My interests include cyber defense, security analysis, systems administration, and incident response.

This portfolio documents how I apply security concepts in hands-on environments: designing systems, implementing controls, troubleshooting problems, and validating the results. Each project is documented with its technical approach, outcomes, and limitations.

## Featured projects

### [Azure Cloud Security Lab](azure-cloud-security-lab/)

**Completed and end-to-end validated · October–December 2026**

Designed and secured a segmented Azure environment with an Ubuntu virtual machine, private subnets, network security groups, host hardening, and centralized security monitoring.

- **Infrastructure security:** No public IP or public inbound ports; layered network and host protections.
- **Host security:** SSH hardening, UFW, AppArmor, seven persistent audit watches, and Bash reporting scripts.
- **Detection engineering:** Azure Monitor Agent, Data Collection Rules, Log Analytics, and KQL-based SSH detection.
- **Validation:** Four controlled SSH connections produced eight collected log records, a threshold-triggered alert, and a confirmed email notification.

**Technologies:** Microsoft Azure, Ubuntu Linux, Bash, OpenSSH, UFW, auditd, Azure Monitor, KQL

[Project overview](azure-cloud-security-lab/) · [Architecture and implementation](azure-cloud-security-lab/IMPLEMENTATION.md) · [Validation evidence](azure-cloud-security-lab/evidence/2026-12-28-validation.md) · [Scripts](azure-cloud-security-lab/scripts/) · [Detection queries](azure-cloud-security-lab/queries/)

### [Network Traffic Monitor Simulator](network-traffic-monitor/)

**Completed · December 2026**

Built a C++ command-line simulator for security event processing, source tracking, and severity-based alert prioritization.

- Flags repeated denied connections and large data transfers using synthetic network events.
- Uses four custom data structures: a circular queue, hash table, binary search tree, and max heap.
- Documents operation complexity, a reproducible demonstration, and capacity limitations.

**Technologies:** C++, data structures, network security, event processing

[Project overview and demo](network-traffic-monitor/) · [Data structure implementation](network-traffic-monitor/datastructures.cpp) · [Detection logic](network-traffic-monitor/networkmonitor.cpp)

## Technical focus

| Area | Practical experience reflected in this portfolio |
| --- | --- |
| Cloud security | Azure virtual networks, NSGs, isolated workloads, Azure Monitor |
| Linux administration | OpenSSH, UFW, auditd, AppArmor, Bash automation |
| Security monitoring | Log Analytics, KQL detection, event correlation concepts, alert validation |
| Software development | C++, custom data structures, debugging, event processing |

## Exploring this repository

- Each project has its own README with an overview, technical details, and results.
- The Azure lab includes a curated screenshot archive, live validation transcript, exported reporting scripts, and detection queries.
- The network monitoring simulator includes source code and build instructions so readers can reproduce the demonstration.

The Azure environment is an isolated student lab; the network monitoring simulator uses synthetic traffic rather than live packet capture. The projects are educational demonstrations, not production security systems.

## Internship interests

I'm seeking opportunities in **cyber defense, security operations, cloud security, systems administration, and incident response** for Summer 2027.

Connect with me on [LinkedIn](https://www.linkedin.com/in/ayden-burnett-377b323b1).
