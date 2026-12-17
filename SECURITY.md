# Security / Безопасность

Use kernels from trusted sources and verify their hashes. The parser has not yet undergone fuzz testing for untrusted input. Do not expose arbitrary file path or download parameters to remote users; store BSP outside the document root. Keep memory and request limits appropriate for the platform. Use isolated contexts and do not destroy a context concurrently with a calculation.

Report reproducible security problems privately to the repository maintainer at DrZimmer@yandex.ru (Telegram: https://t.me/DrZimmer). Include version, platform, minimal input and log; do not publish secrets or private kernels. No security SLA has been established.
