# Week1 实验报告

> **姓名 / 队名**：张三（占位，交稿前改成自己的）
> **日期**：2026-12-05
> **实验环境**：荣耀笔记本 · Windows 11 家庭版（26200）· Intel Core Ultra 5 225H · 32 GB 内存 · KIOXIA 1TB NVMe
> **虚拟机**：Oracle VirtualBox 7.2.22 · Ubuntu 20.04.6 LTS（4 核 / 16 GB / 150 GB 动态磁盘）

---

## 1. 实验任务

| 编号 | 任务 | 交付物 |
|---|---|---|
| 1 | 完成 Ubuntu 系统安装，实现启动切换 | 安装完成截图、启动菜单截图、Ubuntu 桌面截图 |
| 2 | 安装 VSCode 并配置 C++ 环境，运行 Hello World | C++ 插件安装截图、Hello World 运行截图 |
| 3 | 用 Markdown 编写实验报告 | `team_张三_week1_draft.md`（周五）、`team_张三_week1_final.md`（周日） |

> 说明：课程允许用虚拟机完成，本报告记录的是虚拟机方案，并在第 3 节说明为什么放弃实体双系统。

---

## 2. 实现过程（含主要步骤与截图）

### 2.1 环境确认与方案选择

先确认宿主机环境：

```powershell
Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version
Get-Disk | Select-Object Number, FriendlyName, PartitionStyle
(Get-ComputerInfo -Property BiosFirmwareType).BiosFirmwareType
Confirm-SecureBootUEFI
manage-bde -status C:
```

| 项 | 结果 |
|---|---|
| 系统 | Windows 11 家庭版 10.0.26200 |
| 固件 / 分区表 | UEFI / GPT |
| 安全启动 | 开启 |
| BitLocker | 关闭 |
| CPU / 显卡 | Core Ultra 5 225H / Arc 130T（2025 年 Arrow Lake 平台） |
| 无线网卡 | Intel Wi-Fi 6E AX211（PCI `8086:7740`，CNVi 集成） |

最初按任务书尝试**实体双系统**，过程中遇到两个问题（详见第 3 节）：D 盘可压缩空间只有 70 MB；装好后 AX211 无线网卡在 Ubuntu 20.04 下没有驱动、无法联网。由于课程允许用虚拟机完成，最终改用 **VirtualBox + Ubuntu 20.04.6 LTS**。

选择虚拟机的理由：

| 对比项 | 实体双系统 | 虚拟机 |
|---|---|---|
| 无线网络 | AX211 无驱动，无法上网 | 虚拟网卡，免驱，NAT 直接可用 |
| 分区风险 | 需改物理分区表 | 全在 `disk.vdi` 文件内，不动分区 |
| 与 Windows 传文件 | 需重启并挂载 NTFS | 共享文件夹 / SSH / 剪贴板 |
| 快照回滚 | 不支持 | 支持 |

### 2.2 创建虚拟机

用 VirtualBox 命令行创建（等价于图形界面操作）：

```powershell
VBoxManage createvm --name Ubuntu-20.04-Week1 --ostype Ubuntu_64 --register
VBoxManage modifyvm Ubuntu-20.04-Week1 --memory 16384 --cpus 4 --vram 128 `
  --graphicscontroller vmsvga --accelerate3d on `
  --clipboard-mode bidirectional --draganddrop bidirectional `
  --nic1 nat --natpf1 "ssh,tcp,,2222,,22" `
  --boot1 dvd --boot2 disk
VBoxManage createmedium disk --filename D:\VMs\Ubuntu-20.04-Week1\disk.vdi --size 153600
VBoxManage storagectl Ubuntu-20.04-Week1 --name SATA --add sata --controller IntelAhci
VBoxManage storageattach Ubuntu-20.04-Week1 --storagectl SATA --port 0 --device 0 --type hdd --medium D:\VMs\Ubuntu-20.04-Week1\disk.vdi
VBoxManage storageattach Ubuntu-20.04-Week1 --storagectl SATA --port 1 --device 0 --type dvddrive --medium D:\VMs\iso\ubuntu-20.04.6-desktop-amd64.iso
```

| 配置 | 值 | 说明 |
|---|---|---|
| 内存 | 16384 MB | 宿主机 32 GB，分一半 |
| CPU | 4 核 | 宿主机 14 核 |
| 显存 | 128 MB，VMSVGA | 支持较高分辨率 |
| 磁盘 | 150 GB，动态分配 | 初始很小，用多少涨多少 |
| 网络 | NAT + 端口转发 2222→22 | 宿主机可 SSH 进虚拟机 |

**镜像校验**（避免装到一半报错）：

```powershell
Get-FileHash D:\VMs\iso\ubuntu-20.04.6-desktop-amd64.iso -Algorithm SHA256
```

结果 `510CE77A…AAB94DF1`，与官方 `SHA256SUMS` 完全一致。

### 2.3 安装 Ubuntu 20.04

1. 启动虚拟机，选择语言「中文（简体）」→「安装 Ubuntu」。
2. 键盘布局 `Chinese`。
3. 更新选项：取消「安装 Ubuntu 时下载更新」和「安装第三方软件」，加快安装。
4. 安装类型选「**清除整个磁盘并安装 Ubuntu**」。这一步只格式化虚拟机自己的 150 GB 虚拟磁盘（`VBoxManage` 里显示为 `VBOX HARDDISK`），**不影响宿主机 C/D 盘**。
5. 时区 `Shanghai`，创建用户 `jxz`，勾选自动登录。
6. 等待约 15 分钟，安装完成后提示移除安装介质并重启。

> **截图 1：Ubuntu 安装完成**
> ![Ubuntu 安装完成](images/01-ubuntu-install-done.png)

### 2.4 启动菜单与桌面

重启前把虚拟光驱卸载（`VBoxManage storageattach … --medium none`），否则会再次进入安装程序。之后正常进入 GRUB 菜单：

> **截图 2：GRUB 启动菜单**
> ![GRUB 菜单](images/02-grub-menu.png)

> **截图 3：Ubuntu 桌面**
> ![Ubuntu 桌面](images/03-ubuntu-desktop.png)

### 2.5 系统基础配置

```bash
# 换清华源并更新
sudo sed -i 's/archive.ubuntu.com/mirrors.tuna.tsinghua.edu.cn/g; s/security.ubuntu.com/mirrors.tuna.tsinghua.edu.cn/g' /etc/apt/sources.list
sudo apt-get update

# 开发工具
sudo apt-get install -y build-essential gdb git curl vim openssh-server
g++ --version    # g++ 9.4.0
```

为了让宿主机能直接操作虚拟机，配置了 SSH 免密登录：宿主机生成 ed25519 密钥，把公钥写入虚拟机 `~/.ssh/authorized_keys`，之后用 `ssh -p 2222 jxz@127.0.0.1` 即可登录。

### 2.6 VSCode 与 C++ 环境

```bash
sudo dpkg -i code.deb          # 官方 deb 包，比 snap 稳定
code --install-extension /tmp/cpptools.vsix
```

> **截图 4：C/C++ 插件已安装**
> ![C++ 插件](images/04-vscode-cpp-plugin.png)

工程文件放在 `~/week1/code`：

| 文件 | 作用 |
|---|---|
| `hello.cpp` | 主程序 |
| `.vscode/tasks.json` | `g++ -g -Wall -std=c++17` 编译任务（Ctrl+Shift+B） |
| `.vscode/launch.json` | gdb 调试配置（F5） |
| `.vscode/c_cpp_properties.json` | IntelliSense 配置 |

在 VSCode 集成终端里编译运行：

```bash
cd ~/week1/code
g++ -g -Wall -std=c++17 hello.cpp -o hello
./hello
```

> **截图 5：Hello World 运行结果**
> ![Hello World](images/05-hello-world.png)

### 2.7 Git 基本操作

```bash
cd ~/week1
git init
git config user.name  "jxz"
git config user.email "jxz@example.com"
git add .
git commit -m "week1 submit"
git branch -M main
git remote add origin https://github.com/你的账号/你的仓库.git
git push -u origin main
```

> 说明：为了让虚拟机在没有 GitHub 账号的情况下也能完整跑通流程，本次把 origin 设为本机的裸仓库 `/home/jxz/repos/week1.git` 演示了 `git push`；把这条地址换成 GitHub 仓库地址后，命令与效果完全一致。

> **截图 6：push 成功** ![git push](images/06-git-push.png)
> **截图 7：提交记录** ![git log](images/07-git-log.png)

---

## 3. 遇到的问题与解决方法

### 问题 1：实体双系统的 D 盘"可用压缩空间"只有 70 MB

- **现象**：D 盘 626 GB、可用 298 GB，压缩卷界面却只能压 70 MB。
- **排查**：`Get-PartitionSupportedSize` 显示 D 盘下限 626.59 GB；`defrag D: /A /V` 显示空闲空间碎成 7587 块（最大连续块 16.41 GB）；用 `fsutil volume querycluster` 查卷末尾，发现被《鸣潮》的 `pakchunk44-WindowsNoEditor.pak` 占用。同时排除了页面文件、卷影副本、休眠文件、BitLocker。
- **原因**：NTFS「压缩卷」只能从卷末尾切走连续空闲区，且不搬移已有文件；固态硬盘上的"优化"只是 TRIM，不移动数据。
- **解决**：改为压缩系统盘 C（`Resize-Partition` 到 256.61 GB），腾出 43.39 GB 连续空间。

### 问题 2：AX211 无线网卡在 Ubuntu 20.04 下无法使用

- **现象**：进入 Ubuntu 后搜不到任何 Wi-Fi，`ip link` 只有 `lo` 和有线网卡，`dmesg | grep iwlwifi` 无输出。
- **排查**：
  ```bash
  lspci -nnk | grep -iA3 Network
  # 8086:7740 Intel Wi-Fi 6E AX211，Kernel driver in use 为空
  ```
- **原因**：AX211 是 CNVi 集成网卡，Intel 官方要求内核 **5.14+**，而 `8086:7740` 这个设备 ID 直到 6.12 才进入 iwlwifi。Ubuntu 20.04 的 GA 内核是 5.4、HWE 最高 5.15，均不含该 ID 和固件，所以系统里不会生成 `wlan0`。
- **解决**：改用虚拟机方案——虚拟网卡由内核自带驱动，Wi-Fi 驱动问题不再存在。

### 问题 3：安装界面按钮被截断

- **现象**：安装程序在 800×600 分辨率下，底部的「继续 / 现在安装」按钮跑到屏幕外，无法点击。
- **解决**：在安装环境里开终端执行 `xrandr -s 1024x768` 提高分辨率，按钮恢复可见；安装完成后再固定分辨率。

### 问题 4：虚拟机内安装 VSCode 和 C++ 插件失败

- **现象**：`snap install --classic code` 长时间无响应；`code --install-extension ms-vscode.cpptools` 报 `internalConnectMultiple` 网络错误。
- **原因**：snap 商店与 VS Code Marketplace 的 CDN 在国内下载不稳定。
- **解决**：宿主机下载官方 `code.deb`（280 MB）和 GitHub Release 里的 `cpptools-linux-x64.vsix`（135 MB），用 `scp` 传进虚拟机后 `dpkg -i` 与 `code --install-extension *.vsix` 离线安装。

---

## 4. 总结与心得

### 4.1 知识点总结

**（1）虚拟化与 VirtualBox**
虚拟机是共享宿主机 CPU、内存、磁盘文件的完整系统；虚拟网卡由内核内置驱动，因此不受宿主机无线网卡型号限制。NAT 模式下宿主机可通过端口转发访问虚拟机服务（本次用 2222→22 打通 SSH）。

**（2）NTFS 压缩卷的边界**
"可压缩空间"取决于卷末尾最后一个已分配簇，与剩余空间总量无关；专用工具（DiskGenius 等）能搬移数据，Windows 原生压缩不能。

**（3）Linux 硬件支持与内核版本**
驱动随内核发布、固件在 `linux-firmware` 包里。硬件比发行版新时（如 2025 年的 AX211 配 2020 年的 20.04），正确做法是换新内核或新发行版，而不是反复"装驱动"。

**（4）VSCode 的 C++ 工具链**
VSCode 只是编辑器：编译交给 `g++`（`tasks.json`），调试交给 `gdb`（`launch.json` 的 `cppdbg`），IntelliSense 由 `c_cpp_properties.json` 配置。

**（5）Git 的三个区域**
工作区 →（add）→ 暂存区 →（commit）→ 本地仓库 →（push）→ 远程仓库；`git branch -M main` 统一主分支名。

**（6）Markdown 报告规范**
标题、代码块、图片、列表是最常用的四类语法；图片用相对路径便于随仓库迁移。

### 4.2 心得

这次最深的体会是「能用」比「装上了」更重要。实体双系统装完才发现无线网卡没有驱动——2025 年的网卡撞上 2020 年的内核，这不是配置问题，查 Intel 的内核支持表才确认无解。换成虚拟机后，网络、文件互通、快照回滚全部一步到位，对两个半月的项目来说反而更合适。

另一个收获是排查要有证据：D 盘 298 GB 却只能压 70 MB 这种反直觉现象，靠 `defrag /A /V`、`fsutil volume querycluster` 一层层定位到卷尾的单个游戏文件，才敢下结论。遇到 CDN 下载失败，绕道官方 deb 与 GitHub Release 离线安装，也比死等更有效。

---

## 参考资料

- Ubuntu 20.04 下载：<https://releases.ubuntu.com/20.04/>
- VirtualBox：<https://www.virtualbox.org/>
- Intel 无线适配器 Linux 支持表：<https://www.intel.com/content/www/us/en/support/articles/000005511/wireless.html>
- Git 官方文档：<https://git-scm.com/book/zh/v2>
- Markdown 语法：<https://www.markdownguide.org/basic-syntax/>
