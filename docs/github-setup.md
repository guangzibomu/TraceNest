# GitHub 发布说明

这个本地仓库已经配置好，可以发布为开源 GitHub 项目。

## 1. 配置 Git 身份

设置提交记录中显示的名字和邮箱：

```powershell
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
```

建议使用你的 GitHub 邮箱，或者 GitHub 提供的 no-reply 邮箱。

## 2. 创建空 GitHub 仓库

在 GitHub 页面中：

1. 点击 `New repository`。
2. 仓库名填写 `TraceNest`。
3. 选择 `Public`。
4. 不要勾选 README、License 或 .gitignore，因为这些文件本地已经存在。
5. 创建仓库。

## 3. 本地提交

在项目根目录执行：

```powershell
git add .
git commit -m "Initial open-source project setup"
```

## 4. 绑定远程仓库并推送

把 `YOUR_USERNAME` 替换成你的 GitHub 用户名：

```powershell
git remote add origin https://github.com/YOUR_USERNAME/TraceNest.git
git push -u origin main
```

## 说明

- `.vs`、`out`、`dist` 等生成目录已被 `.gitignore` 忽略。
- GitHub Actions 会在 Windows 环境中构建项目，并上传便携版输出文件夹作为 artifact。
- 程序会请求管理员权限，因为 ETW 内核监控需要该权限。
