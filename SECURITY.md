# Security Policy

## Supported version

| Version | Supported |
| --- | :---: |
| 1.0.x | Yes |
| Older development builds | No |

## Reporting a vulnerability

Please do not publish suspected security vulnerabilities in a public issue.
Use the repository host's private security-advisory feature and include:

- A concise description of the impact
- Reproduction steps or a proof of concept
- Affected Starfield, SFSE, and plugin versions
- Relevant logs or crash signatures
- Any proposed mitigation

This native plugin patches validated call sites in the supported Starfield
runtime and interacts with Scaleform UI objects. Security reports should focus
on reproducible memory-safety, arbitrary file access, or code-execution issues
introduced by this project.
