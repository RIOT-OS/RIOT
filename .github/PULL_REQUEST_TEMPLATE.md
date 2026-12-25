<!--
The RIOT community cares a lot about code quality.
Therefore, before describing what your contribution is about, we would like
you to make sure that your modifications are compliant with the RIOT
coding conventions, see https://github.com/RIOT-OS/RIOT/blob/master/CODING_CONVENTIONS.md.
-->

<!--
Issue authors are always welcome to create a PR or PR examples, sometimes this leads to some back 
and forth between author and reviewer over minor things (e.g.: comments, formatting) - this might delay 
the actual fixing of the issue. If you like your PR to be adopted you may leave a note like this.

> [!NOTE]
> This PR may as well be read as an issue with code attached and therefor be overtaken and referenced

or similar 

> [!NOTE]
> please commit/push changes into my branch to reduce the back and forth 

The former author may then also leave a review on the newly created PR. 
- even if it does not drive the process this helps the maintainer(s) that handle the process.

There is no guarantee that your PR is overtaken.
--> 


### Contribution description

<!--
Put here the description of your contribution:
- describe which part(s) of RIOT is (are) involved
- if it's a bug fix, describe the bug that it solves and how it is solved
- you can also give more information to reviewers about how to test your changes
-->


### Testing procedure

<!--
Details steps to test your contribution:
- which test/example to compile for which board and is there a 'test' command
- how to know that it was not working/available in master
- the expected success test output
-->


### Issues/PRs references

<!--
Examples: Fixes #1234. See also #5678. Depends on PR #9876.

Please use keywords (e.g., fixes, resolve) with the links to the issues you
resolved, this way they will be automatically closed when your pull request
is merged. See https://help.github.com/articles/closing-issues-using-keywords/.
-->

### Contribution Checklist

<!--
Pro tip: Open the PR as a draft without any box checked. Then work through the
list and tick the boxes as you go. Once everything is checked, mark
the PR as ready for review.
-->

#### Mandatory measures

<!--
The PR description must be written by a human. You may use LLM ("AI")
tooling to correct spelling, grammar or wording.

You may use tools such as LLMs to translate the PR description to English, if
you also include the original text.

Reviewers may close your PR or convert it to a draft if it is marked as ready
for review with any of these boxes unchecked, or if it is considered
extractive. See our AI policy for details.
-->

- [ ] PR _description_ is mainly authored by a human and concisely explains
      what was changed and why, author(s) have read and followed the
      [Contribution Guidelines] and the [AI Policy] and agree that the PR
      is likely **NOT** extractive: its value for the RIOT community outweighs
      the effort of reviewing, merging, and maintaining it.

[Contribution Guidelines]: https://guide.riot-os.org/general/contributing/
[AI Policy]: https://guide.riot-os.org/general/ai_policy/

#### Additional measures

<!--
If you tick any of these, you are expected to answer reviewers' questions.
Reviewers may close your PR if they suspect false claims about testing.
Logs and photos of testing done will greatly help us understand your contribution.
If you have additional boards to test on, please list them here as well.
-->

- [x] PR author(s) reviewed all the changes.
- [ ] PR author(s) performed compile testing.
- [ ] PR author(s) performed runtime testing on:
  - [ ] `native64` / `native32`.
  - [ ] Real Hardware: <!-- List the hardware you've tested this on here. -->

#### LLM (AI) Usage

<!--
Check none of the following if you did not use any LLM at all. Otherwise, you
*MUST* check all boxes that apply.
You can also specify which LLM(s) you used to help us understand current trends.
-->

- [ ] LLM used for discussion design decisions / requirements / [...].
- [ ] LLM tooling used to review code / test changes.
- [ ] LLM tooling used to generate code.
    - [ ] All of the code is LLM generated.

LLM(s) used:
  - None
