# RIOT Security Policy

All security bugs reported will be silently fixed in `master` and backported
to the previous release.

When CVE numbers are assigned to RIOT vulnerabilities, they are associated with
[CPE] identifiers in the shape of `cpe:2.3:o:riot-os:riot:<VERSION>`.

[CPE]: https://nvd.nist.gov/products/cpe

## Reporting a Vulnerability

If a security issue is discovered, please report it as
[Security Advisory][GSA-report]. Preferably unless it is a critical issue,
we recommend opening a Pull Request fixing the issue.

We try to respond to the report as soon as possible. Due to the current influx
of low quality, AI generated security reports, we may take a bit longer
than we would like.

[GSA-report]: https://github.com/RIOT-OS/RIOT/security/advisories/new

**Before reporting, please confirm that:**

- The issue does have real security implications.
    - If there is no real world security implication, please report it as a
      regular issue instead.
- You have read the report, understand it, and are able to answer questions
  about it.
- The report contains all the details needed to understand it, but not more.
- The report is written concisely and to the point.
    - We often get LLM generated walls of text covering multiple screens that
      can be reworded in one or two sentences without losing any information.
- The underlying issue cannot be fixed with a trivial patch changing at most
  three lines of code.
    - For trivial to fix issues, please consider to open a PR with the fix
      instead. We review and merge PRs with trivial and tiny changes very
      quickly.
- The issue is still present in the `master` branch.
- The affected source code is actually part of our git repo.
    - For security flaws in toolchains or packages, please report the issue
      to the upstream project that does maintain the code instead.
    - If the issue is already fixed upstream and we ship an outdated and
      insecure version, you may report that *in at most two sentences*, or
      (much preferred) just open a PR to update the package.

### Classification of a vulnerability

Unless the reporter explicitly requests not to do so,
the RIOT security maintainers may declassify an issue
if the issue is not deemed critical --
for example when it requires an unlikely combination of circumstances and/or configuration options,
or when it can only be exploited by a user who gains no additional privileges.

## Notification of a Vulnerability

After a fix is provided the security issue will be privately disclosed to the
original reporter and RIOT security maintainers. A public announcement of the
security fix will be made two weeks after the point release, though this may
vary depending on the severity and ability of RIOT security maintainers to
provide the fix.
