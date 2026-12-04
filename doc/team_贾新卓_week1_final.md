# Week1 实验报告

> **姓名 / 队名**：贾新卓（第 4 组，学号 2005030059）
>
> **版本**：v2.0 最终版（2026-12-04 周五提交）
>
> **实验环境**：荣耀笔记本 · Windows 11 家庭版（26200）· Intel Core Ultra 5 225H · 32 GB 内存 · KIOXIA 1TB NVMe
>
> **虚拟机**：Oracle VirtualBox 7.2.22 · Ubuntu 20.04.6 LTS（4 核 / 16 GB / 150 GB 动态磁盘）
>
> **GitHub 仓库**：<https://github.com/hncdebaba/work_2005030059>
>
> **进度安排**：12 月 2 日提交初版 → 12 月 3 日课堂讲解 → 12 月 4 日提交本最终版

---

## 1. 本周任务

| 编号 | 任务 | 交付物 |
|---|---|---|
| 1 | 完成 Ubuntu 系统安装，实现启动切换 | 安装完成截图、启动菜单截图、Ubuntu 桌面截图 |
| 2 | 安装 VSCode 并配置 C++ 环境，运行 Hello World | C++ 插件安装截图、Hello World 运行截图 |
| 3 | 用 Markdown 编写实验报告 | `team_贾新卓_week1_final.md`（最终版） |

> 说明：课程允许用虚拟机完成，本报告记录的是虚拟机方案，并在第 3 节说明为什么放弃实体双系统。

---

## 2. 实现过程（含遇到的问题与解决办法）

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

最初按任务书尝试**实体双系统**：当天上午完成安装、能正常进入 Ubuntu 桌面，但进去后完全无法联网（详见 2.8 节问题 2）。排查确认是 AX211 无线网卡与 Ubuntu 20.04 内核存在硬件代差，无法在系统内修复。下午与老师确认课程允许使用虚拟机后，删除了实体双系统分区，改用 **VirtualBox + Ubuntu 20.04.6 LTS**。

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
> ![Ubuntu 安装完成](../imgs/01-ubuntu-install-done.png)

### 2.4 启动菜单与桌面

重启前把虚拟光驱卸载（`VBoxManage storageattach … --medium none`），否则会再次进入安装程序。之后正常进入 GRUB 菜单：

> **截图 2：GRUB 启动菜单**
> ![GRUB 菜单](../imgs/02-grub-menu.png)

> **截图 3：Ubuntu 桌面**
> ![Ubuntu 桌面](../imgs/03-ubuntu-desktop.png)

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
> ![C++ 插件](../imgs/04-vscode-cpp-plugin.png)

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
> ![Hello World](../imgs/05-hello-world.png)

### 2.7 Git 基本操作

```bash
cd ~/week1
git init
git config user.name  "贾新卓"
git config user.email "hncdebaba@users.noreply.github.com"
git add .
git commit -m "week1 submit"
git branch -M main
git remote add origin https://github.com/hncdebaba/work_2005030059.git
git push -u origin main
```

> **截图 6：push 成功**
>
> ![git push](../imgs/06-git-push.png)
>
> **截图 7：提交记录**
>
> ![git log](../imgs/07-git-log.png)

### 2.8 遇到的问题与解决

#### 问题 1：实体双系统的 D 盘"可用压缩空间"只有 70 MB

- **现象**：D 盘 626 GB、可用 298 GB，压缩卷界面却只能压 70 MB。
- **排查**：`Get-PartitionSupportedSize` 显示 D 盘下限 626.59 GB；`defrag D: /A /V` 显示空闲空间碎成 7587 块（最大连续块 16.41 GB）；用 `fsutil volume querycluster` 查卷末尾，发现被一个大型游戏资源文件（`pakchunk44-WindowsNoEditor.pak`）占用。同时排除了页面文件、卷影副本、休眠文件、BitLocker。
- **原因**：NTFS「压缩卷」只能从卷末尾切走连续空闲区，且不搬移已有文件；固态硬盘上的"优化"只是 TRIM，不移动数据。
- **解决**：改为压缩系统盘 C（`Resize-Partition` 到 256.61 GB），腾出 43.39 GB 连续空间。

#### 问题 2：实机双系统装好后无法联网（本次最关键的问题）

- **现象**：当天早上按计划完成了实体双系统安装，能正常进入 Ubuntu 桌面，但进去之后**完全无法联网**——设置里的 Wi-Fi 列表是空的，浏览器打不开网页，`apt update` 直接超时。
- **排查过程**：
  1. `ip link` → 只有 `lo` 和有线网卡，**没有 `wlan0`**，说明系统根本没识别到无线网卡；
  2. `lspci -nnk | grep -iA3 Network` → `8086:7740 Intel Wi-Fi 6E AX211`，`Kernel driver in use` 为空；
  3. `dmesg | grep iwlwifi` → 无任何输出；
  4. `rfkill list` → 没有软/硬封锁，排除开关问题；
  5. 尝试安装 `linux-firmware` 与升级 HWE 内核（5.15），重启后依然没有 `wlan0`。
- **原因**：AX211 是 CNVi 集成网卡（设备 ID `8086:7740`）。Intel 官方要求 AX211 至少内核 **5.14**，而这个具体设备 ID 直到 **6.12** 才进入 iwlwifi 驱动。Ubuntu 20.04 的 GA 内核是 5.4、HWE 最高只到 5.15，两者都不包含该 ID 与对应固件，所以系统根本不会生成无线接口。这不是配置错误，而是**硬件代差**（2025 年的网卡装在 2020 年的系统上）。
- **尝试过但不划算的方案**：
  - 手编译新版 iwlwifi 驱动并回填固件：可行但没有网络就无法下载编译依赖，陷入死循环；
  - 先换 USB 网卡/手机共享联网再升级内核：可以，但 Ubuntu 20.04 的 HWE 上限就是 5.15，仍然不认这块网卡。
- **最终解决**：向老师确认课程**允许使用虚拟机**后，删除实体双系统分区，改用 **VirtualBox + Ubuntu 20.04.6 虚拟机**。虚拟机的网卡是虚拟设备（内核自带驱动），Wi-Fi 驱动问题随之消失，同时也不再有分区和引导风险。

#### 问题 3：安装界面按钮被截断

- **现象**：安装程序在 800×600 分辨率下，底部的「继续 / 现在安装」按钮跑到屏幕外，无法点击。
- **解决**：在安装环境里开终端执行 `xrandr -s 1024x768` 提高分辨率，按钮恢复可见；安装完成后再固定分辨率。

#### 问题 4：虚拟机内安装 VSCode 和 C++ 插件失败

- **现象**：`snap install --classic code` 长时间无响应；`code --install-extension ms-vscode.cpptools` 报 `internalConnectMultiple` 网络错误。
- **原因**：snap 商店与 VS Code Marketplace 的 CDN 在国内下载不稳定。
- **解决**：宿主机下载官方 `code.deb`（280 MB）和 GitHub Release 里的 `cpptools-linux-x64.vsix`（135 MB），用 `scp` 传进虚拟机后 `dpkg -i` 与 `code --install-extension *.vsix` 离线安装。

---

---

## 3. 结果展示

任务一至任务三全部完成：系统可正常启动、通过 NAT 联网、可编译运行 C++、代码已推送到 GitHub 仓库（<https://github.com/hncdebaba/work_2005030059>）。关键截图如下：

| 截图 | 内容 | 说明 |
|---|---|---|
| 截图 1 | Ubuntu 安装完成 | 提示移除安装介质并重启 |
| 截图 2 | GRUB 启动菜单 | 可正常进入 Ubuntu |
| 截图 3 | Ubuntu 桌面 | 20.04.6 LTS，自动登录 |
| 截图 4 | VSCode C/C++ 插件 | `ms-vscode.cpptools` 已安装并启用 |
| 截图 5 | Hello World 运行 | VSCode 集成终端输出 4 行结果 |
| 截图 6 | GitHub 同步 | `git remote` / `git log` / `git ls-remote` 对得上 |
| 截图 7 | 提交记录 | `git log --oneline --graph` |

与实际预期的差距：

1. **方案变更**：原计划实体双系统，因 AX211 无线网卡在 Ubuntu 20.04 下无驱动，改为虚拟机完成（已获老师同意），任务一的"切换启动"变为虚拟机启动。
2. **性能差距**：虚拟机无 GPU 直通，3D 渲染与训练类任务性能有限，后续自动化项目需重新评估（可能需要双系统或云 GPU）。
3. **耗时差距**：受国内下载环境影响，VSCode 与插件改用离线 `.deb` / `.vsix` 安装，比原计划多花约 30 分钟。

## 4. 感悟心得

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
