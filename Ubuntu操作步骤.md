# 在 Ubuntu 里完成任务 1/2/3 的逐步操作

> 适用：已装好 Ubuntu 20.04 双系统，能从 GRUB 进入。
> 全程只需要键盘和终端，命令直接复制粘贴。
> 每一步都写了「你会看到什么」，对不上就停下来看最后面的《排查》一节。

---

## 第 0 步：开机进 Ubuntu

1. 插着 Ventoy U 盘也可以，**建议拔掉**，避免又进安装菜单。
2. 开机 → 出现 GRUB 菜单 → 用方向键选 **Ubuntu** → 回车。
3. 输入安装时设的密码登录。

> 如果直接进了 Windows，说明 GRUB 没被优先启动：重启按 **F12**，选 `ubuntu` 那一项。

---

## 第 1 步：打开终端

按 **Ctrl + Alt + T**，出现黑底窗口，提示符类似：

```
j1234@honor:~$
```

后续所有命令都在这个窗口里执行。**每敲完一行按回车**。

---

## 第 2 步：先联网（关键，不联网后面全卡住）

本机无线网卡（Intel AX211）在 20.04 下没有驱动，**Wi-Fi 永远搜不到**，这是内核版本问题，别在这上面浪费时间。

用手机 USB 共享：

1. 数据线把手机连到电脑。
2. 手机上：设置 → 个人热点/网络共享 → 打开 **USB 共享网络**（安卓叫"USB 网络共享"，iPhone 叫"个人热点"并选 USB）。
3. 回到终端执行：

```bash
ping -c 2 223.5.5.5
```

**成功的样子**：两行 `64 bytes from 223.5.5.5 ...`，`0% packet loss`。

**失败**：回到第 0 步检查数据线是否支持传输（有的线只能充电）；或在手机上确认共享开关真的打开了。

---

## 第 3 步：校准时间

时间不对会导致 `apt` 报证书错误（`Certificate verification failed`）。

```bash
timedatectl
```

看 `Local time` 是否和手机一致。不一致就：

```bash
sudo timedatectl set-ntp true
```

（如果和 Windows 来回切换后时间总差 8 小时，执行 `timedatectl set-local-rtc 1 --adjust-system-clock`。）

---

## 第 4 步：更新系统 + 装常用工具

```bash
sudo apt update
sudo apt upgrade -y
sudo apt install -y git vim curl build-essential gdb
```

**成功的样子**：最后出现 `g++ --version` 能输出版本号：

```bash
g++ --version
# g++ (Ubuntu 9.4.0-1ubuntu1~20.04.2) 9.4.0
```

> 换源（可选，国内更快）：
> ```bash
> sudo cp /etc/apt/sources.list /etc/apt/sources.list.bak
> sudo sed -i 's|http://.*archive.ubuntu.com|https://mirrors.tuna.tsinghua.edu.cn|g; s|http://.*security.ubuntu.com|https://mirrors.tuna.tsinghua.edu.cn|g' /etc/apt/sources.list
> sudo apt update
> ```

---

## 第 5 步：安装 VSCode

```bash
sudo snap install --classic code
```

**成功的样子**：`code 1.xx.x from Visual Studio Code (vscode✓) installed`。

验证：终端输入 `code --version`，能打印版本号。

---

## 第 6 步：安装 C/C++ 插件

```bash
code --install-extension ms-vscode.cpptools
```

**成功的样子**：`Extension 'ms-vscode.cpptools' was successfully installed.`

`code` 打开后，左侧「扩展」图标里能看到 **C/C++** 已启用。

> **📸 截图 4**：打开 VSCode → 左侧扩展面板 → 找到 C/C++ → 截全屏
> ```bash
> gnome-screenshot -f ~/week1/images/04-vscode-cpp-plugin.png
> ```
> （先做第 7 步再截图，因为要先有 `~/week1/images` 目录）

---

## 第 7 步：把 Windows 上的资料拷到 Ubuntu

我已在 Windows 的 **D:\week1** 放好整套文件（报告、手册、代码、截图目录）。

1. 打开文件管理器，左侧点 **Data**（就是 D 盘），进入 `week1`，确认能看到 `team_张三_week1_draft.md`。
2. 终端执行：

```bash
ls /media/$USER/
# 应能看到 Data 和 Windows

cp -r /media/$USER/Data/week1 ~/week1
ls ~/week1
# 应看到 code  images  team_张三_week1_draft.md  双系统安装手册.md
```

**如果 `/media/$USER/` 里没有 Data**（没自动挂载）：

```bash
lsblk                      # 找到 626.7G 的 nvme0n1p4
sudo mkdir -p /mnt/data
sudo mount -t ntfs /dev/nvme0n1p4 /mnt/data
cp -r /mnt/data/week1 ~/week1
```

---

## 第 8 步：编译运行 Hello World

```bash
cd ~/week1/code
g++ -g hello.cpp -o hello
./hello
```

**成功的样子**：

```
Hello, World!
------------------------
Running on Ubuntu 20.04 (LTS 2020)
1+2+3+4+5 = 15
------------------------
VSCode + g++ + gdb 环境验证成功。
```

再验证 VSCode 里也能跑：

```bash
code ~/week1/code
```

- 按 **Ctrl + Shift + B** → 选择 `build hello` → 编译
- 按 **F5** → 选择 `调试 hello` → 底部终端输出同样内容

> **📸 截图 5**：终端里 `./hello` 的输出（或 VSCode 调试终端）
> ```bash
> gnome-screenshot -f ~/week1/images/05-hello-world.png
> ```

---

## 第 9 步：补齐系统截图

### 9.1 Ubuntu 桌面（简单）

```bash
gnome-screenshot -f ~/week1/images/03-ubuntu-desktop.png
```

### 9.2 GRUB 启动菜单（要手机拍）

GRUB 界面在进入系统之前，**系统里的截图工具拍不到**。

1. 重启电脑。
2. 盯着屏幕，GRUB 菜单一出来就用手机拍。
3. 拍好传到电脑（微信文件传输助手/数据线都行），重命名为 `02-grub-menu.png` 放进 `~/week1/images/`。

> 菜单停留时间不够？在 Ubuntu 里改：
> ```bash
> sudo nano /etc/default/grub
> # GRUB_TIMEOUT=10
> sudo update-grub
> ```

### 9.3 Ubuntu 安装完成界面（如果当时没拍）

这个界面在装完后就不再出现。两种补救：

**办法 A（推荐）**：插入 Ventoy U 盘重启 → 进安装菜单 → 选 `Try Ubuntu` → 桌面双击 `Install Ubuntu` → 一路下一步到**分区确认页** → 截这张图，然后点「退出」关掉安装器，不要点「现在安装」。
把截图命名为 `01-ubuntu-install-done.png`，报告里注明这是安装过程的界面。

**办法 B**：如果当时用手机拍了安装过程，直接用那张。

---

## 第 10 步：配置 Git 并推送

### 10.1 先在 GitHub 建仓库

浏览器打开 github.com → 右上角 `+` → New repository → 名字如 `week1` → **不要**勾选 README → Create。

### 10.2 设置身份

```bash
git config --global user.name "张三"
git config --global user.email "你的邮箱@example.com"
```

### 10.3 初始化并提交

```bash
cd ~/week1
git init
git add .
git commit -m "week1 submit"
git branch -M main
git remote add origin https://github.com/你的账号/week1.git
git push -u origin main
```

推送时会提示输入用户名和密码。**注意：GitHub 现在不接受账号密码，密码处要填 Personal Access Token**：

> GitHub → 右上角头像 → Settings → Developer settings → Personal access tokens → Tokens (classic) → Generate new token → 勾选 `repo` → 生成后复制（只显示一次），粘贴到密码处。

**成功的样子**：`main -> main`、`branch 'main' set up to track 'origin/main'`。

> **📸 截图 6**：`git push` 成功那几行
> **📸 截图 7**：`git log --oneline --graph`

```bash
git log --oneline --graph
gnome-screenshot -f ~/week1/images/06-git-push.png    # 在 push 完成时拍
```

---

## 第 11 步：检查报告

```bash
cd ~/week1
ls images/
# 应该有 00~07 共 8 张 png

cat team_张三_week1_draft.md | head -30
```

用 VSCode 打开预览：

```bash
code team_张三_week1_draft.md
```

按 **Ctrl + Shift + V** 打开 Markdown 预览，从头翻一遍：

- [ ] 每张图片都能显示（不能显示说明文件名/路径不对）
- [ ] 【待补】的地方都改成了实际内容
- [ ] 姓名、日期改成自己的
- [ ] 问题记录里至少有 2 个真实遇到过的问题

---

## 第 12 步：生成终稿并提交

周日把 draft 复制成 final：

```bash
cp team_张三_week1_draft.md team_张三_week1_final.md
git add .
git commit -m "week1 final"
git push
```

---

## 排查

| 现象 | 原因 | 解决 |
|---|---|---|
| `ping 223.5.5.5` 不通 | 手机共享没开好 / 数据线只能充电 | 换线，重开共享；`ip -br addr` 看有没有 `enx…` 网卡 |
| `apt update` 报 `Could not resolve` | DNS 问题 | `echo 'nameserver 223.5.5.5' \| sudo tee /etc/resolv.conf` |
| `apt update` 报证书错误 | 系统时间不对 | `sudo timedatectl set-ntp true` |
| `snap install code` 卡住 | snapd 未启动 | `sudo systemctl restart snapd` |
| `code` 命令找不到 | snap 未装成功 | `sudo snap install --classic code` 重试 |
| 挂载 D 盘报 `read-only` | 快速启动没关 | 回 Windows 执行 `powercfg /h off` 后重启 |
| `git push` 报 403 | 密码填的是账号密码 | 改用 Personal Access Token |
| 截图文件名带空格 | gnome-screenshot 默认名 | 我给的命令用了 `-f` 指定文件名，不会出现这问题 |

---

## 顺序总结（照这个顺序做最快）

```
开机进 Ubuntu
  → Ctrl+Alt+T 终端
  → 手机 USB 共享联网
  → timedatectl 校时
  → apt update / 装工具
  → snap 装 VSCode + C++ 插件
  → 从 D:\week1 拷到 ~/week1
  → 编译运行 hello（截图 5）
  → 补截图 1/2/3/4
  → 建 GitHub 仓库 → git push（截图 6/7）
  → 检查报告 → 生成 final
```
