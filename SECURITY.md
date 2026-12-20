# Security Policy

## Supported versions
Odontary has no stable release yet. Only the latest commit on `main` and the latest tagged pre-release are considered for fixes.

## Reporting a vulnerability
Do not open a public issue. Use GitHub's private vulnerability reporting: on the repository page choose **Security → Report a vulnerability**. (The maintainer must have private vulnerability reporting enabled in the repository settings; no security email address is published.)

Please include affected version or commit, platform, reproduction steps and impact. Do not include real patient data; use synthetic files.

## Handling
The maintainer will acknowledge reports, assess severity, prepare a fix and coordinate disclosure. Please allow reasonable time before public disclosure.

## Sensitive data
Odontary processes potentially sensitive medical images locally. Report any behaviour that could leak identifiers: network access, identifiers in logs or temporary files, or unsafe handling of project data. See [docs/PRIVACY_AND_SECURITY.md](docs/PRIVACY_AND_SECURITY.md).
