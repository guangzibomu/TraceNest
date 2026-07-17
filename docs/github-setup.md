# GitHub Setup

This repository is ready to publish as an open-source GitHub project.

## 1. Configure Git Identity

Set the name and email that should appear in commits:

```powershell
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
```

Use the same email address as your GitHub account, or use your GitHub no-reply email address.

## 2. Create an Empty GitHub Repository

On GitHub:

1. Click `New repository`.
2. Name it `TraceNest`.
3. Choose `Public`.
4. Do not add README, license, or gitignore on GitHub. They already exist locally.
5. Create the repository.

## 3. Commit Locally

From the project root:

```powershell
git add .
git commit -m "Initial open-source project setup"
```

## 4. Connect the Remote

Replace `YOUR_USERNAME` with your GitHub username:

```powershell
git remote add origin https://github.com/YOUR_USERNAME/TraceNest.git
git push -u origin main
```

## Notes

- Generated folders such as `.vs`, `out`, and `dist` are ignored.
- GitHub Actions builds the project on Windows and uploads the package folder as an artifact.
- The executable requests administrator elevation because ETW kernel monitoring requires it.
