# Security Policy

## Supported Versions

Use the table below to see which versions of **Obino** are currently receiving security updates.

| Version | Supported |
| ------- | --------- |
| 0.x-α   | ✓         |
<!--✓✗-->

---

## Reporting a Vulnerability

**Please do not report security vulnerabilities through public GitHub issues, discussions, or pull requests.**

Instead, please report them privately using one of the following methods:

* **GitHub Private Vulnerability Reporting:** Submit a report directly through our [Security Advisories page](https://github.com/obinolang/obino/security/advisories/new). *(Recommended)*
* **Email:** Send an email to **[obinolang@gmail.com](mailto:obinolang@gmail.com)** with the subject line `[SECURITY VULNERABILITY NAME] (Obino) - Brief Description`.

### What to Include in Your Report
To help us triage and resolve the issue quickly, please include:

1. **Type of vulnerability** (e.g., SQL injection, XSS, authentication bypass, buffer overflow).
2. **Affected version(s)** and environment configuration.
3. **Step-by-step instructions** or a proof-of-concept (PoC) script to reproduce the issue.
4. **Potential impact** of the vulnerability and how an attacker might exploit it.

---

## Disclosure & Response Timeline

We take all security reports seriously and follow a coordinated disclosure process:

* **Acknowledgment:** You will receive a confirmation within **48 hours** that we have received your report.
* **Assessment & Updates:** We will investigate the issue and provide a status update within **5 business days**, including an estimated timeline for a fix.
* **Resolution:** Once a patch is ready, we will coordinate a release date with you before publicly disclosing the vulnerability or publishing a CVE.

---

## Scope & Safe Harbor

* **In Scope:** The core codebase in `https://github.com/obinolang/obino` and official release artifacts.
* **Out of Scope:** Third-party dependencies (please report those upstream), automated scanner output without a verifiable exploit, and denial-of-service (DoS) attacks against our infrastructure.

We will not pursue legal action against researchers who follow this policy in good faith and avoid accessing, modifying, or destroying user data during testing.