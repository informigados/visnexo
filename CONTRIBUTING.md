# Contributing to Visnexo

Open a GitHub issue for a bug or feature request. For bugs, include the Visnexo version, Windows version, source type, expected result, and steps to reproduce. Use synthetic or sanitized examples when possible. Keep camera credentials, local addresses, and private media out of issues and pull requests.

Keep pull requests focused and explain how you verified the change. Follow the build instructions in the [README](README.md). For interface changes, check both themes and the four translations in `i18n/catalog.json`. Brazilian Portuguese is the source language for interface strings.

For gateway changes, describe the stream format and whether the test used a physical camera or a simulated input. The interface test can exercise opening and reopening a gateway source when `VISNEXO_TEST_GATEWAY` points to an authorized test HLS playlist on a private IPv4 address.

For security reports, follow the [security policy](SECURITY.md).
