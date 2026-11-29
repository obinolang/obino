# Contributing to Obino

Thank you for your interest in contributing to **Obino**! Whether you are fixing a typo, reporting a bug or proposing a new feature, your help is appreciated.

## Code of Conduct

This project adheres to the [Code of Conduct](CODE_OF_CONDUCT.md). By participating, you are expected to uphold this code. Please report unacceptable behaviour to **[obinolang@gmail.com](mailto:obinolang@gmail.com)**.

## How can I contribute?

* **Reporting bugs:** Help us identify issues by submitting clear, reproducible bug reports.
* **Suggest features:** Propose new functionality or improvements to existing tools.
* **Improve documentation:** Clarify README instructions, add code comments, or fix typos.
* **Submit code:** Pick up an issue labelled `good first issue` or `help wanted` and submit a pull request.

>ⓘ **Have a question?** Please use [GitHub Discussions](https://github.com/obinolang/obino/discussions) rather than the issue tracker for general questions or usage help.

---

## Reporting Bugs

Before creating a new bug report, please search the [existing issues](https://github.com/obinolang/obino/issues) to ensure it hasn't already been reported. If it hasn't, open a new issue and include:

1. **A clear, descriptive title.**
2. **Environment details:** OS, Obino version, etc.
3. **Steps to reproduce:** Exact commands or actions that trigger the bug.
4. **Expected behaviour:** What you thought would happen versus what actually occurred (include error logs or screenshots if helpful).

*Please do **not** report security vulnerabilities in public issues. Follow the instructions in [SECURITY.md](SECURITY.md) instead.*

---

## Suggesting Features

Open a new issue with the `enhancement` label and describe:

* **The problem:** What frustration or limitation does this solve?
* **The proposed solution:** How should the feature work from a user's perspective?
* **Alternatives considered:** Any workarounds or other approaches you've thought about.

*For major architectural changes, please wait for maintainer feedback before writing code.*

---

## Local Development Setup

To get the project running locally, paste this into your terminal:

```bash
# Step 1. clone the repository
git clone https://github.com/obinolang/obino.git
cd obino

# Step 2. build the project
python3 build.py
```

---

## Pull Request Process

1. **Create a new branch** from `main` using a descriptive name (e.g., `fix/generic-aliasing` or `feat/list-sort-function`).
2. **Make your changes**, adhering to the project's existing code style and conventions.
3. **Add or update tests** to cover your changes.
4. **Build and run your tests** locally to ensure there are no regressions.
5. **Commit your changes** with clear, concise commit messages (e.g., following [Conventional Commits](https://conventionalcommits.org)).
6. **Open a Pull Request** against `main`. Link any relevant issues in the description (e.g., `Closes #123`).

### What to Expect After Submitting
* Automated CI checks will run on your PR. If any fail, please review the logs and push fixes.
* Maintainers aim to review pull requests within 3–5 business days, however that time frame is not certain and you may be reviewed earlier or later.

---

## Style Guidelines

* **Code Style:** We believe that code should describe itself. If your code needs comments so you know what you are doing, you should try to make the code more readable, the only exception being if it is performance-critical code.
* **Documentation:** Update the `README.md` or relevant docs if your change alters user workflows.