# Week1 实验报告

> **姓名 / 队名**：张三（占位，交稿前改成自己的）
> **日期**：2026-12-05
> **实验环境**：荣耀笔记本 · Windows 11 家庭版（26200）· Intel Core Ultra 5 225H · Intel Arc 130T 核显 · 32 GB 内存 · KIOXIA 1TB NVMe · UEFI + GPT · Secure Boot 开启 · BitLocker 关闭
> **说明**：文中图片需用真实截图替换；标注【待补】处填入实际操作中观察到的现象与数值。

---

## 1. 实验任务

| 编号 | 任务 | 交付物 |
|---|---|---|
| 1 | 安装 Windows 11 + Ubuntu 20.04 双系统，实现启动切换 | Ubuntu 安装过程/完成截图、双系统启动菜单截图、Ubuntu 桌面截图 |
| 2 | 安装 VSCode 并配置 C++ 环境，运行 Hello World | C++ 插件安装截图、Hello World 运行截图 |
| 3 | 用 Markdown 编写实验报告 | `team_张三_week1_draft.md`（周五）、`team_张三_week1_final.md`（周日） |

---

## 2. 实现过程（含主要步骤与截图）

### 2.1 环境确认

安装前先确认固件、分区表、安全启动、加密状态，避免装到一半才发现不兼容：

```powershell
Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version
Get-Disk | Select-Object Number, FriendlyName, PartitionStyle
(Get-ComputerInfo -Property BiosFirmwareType).BiosFirmwareType
Confirm-SecureBootUEFI
manage-bde -status C:
```

| 项 | 结果 | 对安装的影响 |
|---|---|---|
| 系统 | Windows 11 家庭版 10.0.26200 | 支持 UEFI 引导 |
| 固件 | UEFI | 只能使用 GPT + EFI 分区，不能用 MBR/Legacy |
| 安全启动 | 开启（True） | Ubuntu 20.04 的 shim 有微软签名，可正常引导；装闭源驱动需登记 MOK |
| BitLocker | 完全解密、保护关闭 | 不需要备份恢复密钥 |
| 内存 | 32 GB | swap 需求不大 |
| CPU / 显卡 | Core Ultra 5 225H / Arc 130T | 2025 年 Arrow Lake 平台，对旧内核不友好（见问题 3） |

分区表（磁盘 0，954 GB）：

| 分区 | 大小 | 内容 |
|---|---|---|
| p1 | 200 MB | EFI 系统分区（ESP），存放 Windows Boot Manager |
| p3 | 256.61 GB | C:（Windows） |
| p8 | **43.39 GB** | ext4，Ubuntu 根分区（后建） |
| p4 | 626.66 GB | D:（数据盘，298.9 GB 可用） |
| p5–p7 | 1 / 25 / 1 GB | Windows 恢复分区 |

### 2.2 磁盘准备：D 盘压不动的原因排查

**现象**：D 盘 626.66 GB，可用空间 298.9 GB，但在「磁盘管理 → 压缩卷」里"可用压缩空间大小"只有 **70 MB**，输入更大的值会被拒绝。

**第一次尝试**：执行磁盘优化（碎片整理）。没有改善。

复盘时理解了原因：Windows 11 在 NVMe 固态上把"优化"实现为 **TRIM**，只通知闪存哪些块可回收，**不移动文件**；而"压缩卷"的可压缩量取决于**卷末尾最后一个已分配簇**的位置，两者是两件事。

**第二步：定位根因。** 用管理员权限查各卷的可压缩下限：

```powershell
Get-PartitionSupportedSize -DriveLetter C   # SizeMin = 256.61 GB
Get-PartitionSupportedSize -DriveLetter D   # SizeMin = 626.59 GB → 只能压 70 MB
```

再逐一排除常见的"不可移动文件"：

| 可疑项 | 检查命令 | 结果 |
|---|---|---|
| 页面文件 | `Get-CimInstance Win32_PageFileSetting` | 只在 C 盘，D 盘没有 |
| 卷影副本/系统还原 | `vssadmin list shadowstorage` | 只有 C 盘 5.96 GB，D 盘为"找不到满足查询的项目" |
| 休眠文件 | `powercfg /a` | 休眠已关闭 |
| BitLocker | `manage-bde -status D:` | 未加密 |

`defrag D: /A /V` 给出的关键线索：**空闲空间有 7587 块，最大连续块仅 16.41 GB**，说明空闲被"打散"，不在卷尾。

最后用 `fsutil` 直接查卷末尾的簇归谁：

```powershell
# 卷共 164,274,431 个 4KB 簇，从末尾向前查
fsutil volume querycluster D: 164224431
# 群集 ... 被 ----D \Wuthering Waves Game\Client\Content\Paks\pakchunk44-WindowsNoEditor.pak::$DATA 使用
```

**根因**：D 盘末尾（约 626.47 GB 处）仍被《鸣潮》的 `pakchunk44-WindowsNoEditor.pak` 占用，而 Windows 原生"压缩卷"不搬移文件，只能从卷尾切走连续空闲区 → 只剩 70 MB。

**方案取舍**：

| 方案 | 可腾出 | 结论 |
|---|---|---|
| 继续压缩 D 盘 | 0 | 原生工具无解 |
| 第三方工具压 D | 最多 100 GB | 需搬移约 90 GB 游戏数据，耗时且有断电风险 |
| 删除《鸣潮》 | 90 GB | 代价太大 |
| **压缩 C 盘** | **43.39 GB** | 系统盘末尾是连续空闲区，原生在线压缩即可，无需重启、不丢数据 |

**最终做法**：把 C 盘压到系统允许的下限：

```powershell
$min = (Get-PartitionSupportedSize -DriveLetter C).SizeMin
Resize-Partition -DriveLetter C -Size $min
```

执行耗时约 7 秒：

| 项 | 压缩前 | 压缩后 |
|---|---|---|
| C: 大小 | 300 GB | 256.61 GB |
| 未分配 | 0 | **43.39 GB（256.83 – 300.21 GB）** |
| D: | 626.66 GB | 未动，数据完好 |

> **截图 0：磁盘管理中压缩后出现的 43.39 GB 未分配空间**
> ![压缩后的未分配空间](images/00-disk-unallocated.png)

### 2.3 制作启动 U 盘

用 **Ventoy** 制作（一次写入，之后直接把 ISO 拷进 U 盘即可，不用反复格式化）：

1. Ventoy 安装到 57 GB 的 U 盘，生成 57.3 GB 的 exFAT 数据分区（E:）和 32 MB 的 VTOYEFI 分区（F:）。
2. 把 `ubuntu-20.04.6-desktop-amd64.iso` 直接复制到 E: 根目录。

**镜像完整性校验**（关键一步，避免装到一半报错）：

```powershell
Get-FileHash 'E:\ubuntu-20.04.6-desktop-amd64.iso' -Algorithm SHA256
```

| 项 | 值 |
|---|---|
| 文件大小 | 4,351,463,424 字节（4.05 GiB） |
| 本地 SHA256 | `510ce77afcb9537f198bc7daa0e5b503b6e67aaed68146943c231baeaab94df1` |
| 官方 SHA256 | 与上面一致（取自镜像站 `SHA256SUMS`） |

### 2.4 BIOS 与启动顺序

荣耀笔记本：开机连按 **F2** 进 BIOS，**F12** 进启动菜单。

| 项 | 设置 | 原因 |
|---|---|---|
| Boot Mode | UEFI | 与 GPT 分区表匹配 |
| Secure Boot | 开启 | Ubuntu 的 shim 有微软签名；Ventoy 首次启动需按提示登记 MOK 密钥 |
| 启动顺序 | **USB 第一，Windows 第二** | 用 BCD 固件项调整，见下 |

用管理员 PowerShell 把 U 盘固件启动项提到第一位：

```powershell
bcdedit /enum "{fwbootmgr}"
bcdedit /set "{fwbootmgr}" displayorder "{934eef85-ed33-11f1-a70b-806e6f6e6963}" /addfirst
```

调整后顺序：`EFI USB Device (USB)` → `Windows Boot Manager` → 通用 USB/DVD/Network。不插 U 盘时自动跳到 Windows。

安装前关闭 Windows 快速启动（否则 NTFS 带脏位，Ubuntu 无法读写 Windows 分区）：

```powershell
powercfg /h off
Set-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Power' -Name HiberbootEnabled -Value 0
```

### 2.5 安装 Ubuntu 20.04 与分区

1. 从 U 盘启动 → Ventoy 菜单 → 选择 `ubuntu-20.04.6-desktop-amd64.iso`。
2. 首次启动如遇 Secure Boot 提示，选择 `Enroll key from disk` → 选 VTOYEFI 分区 → `ENROLL_THIS_KEY_IN_MOKMANAGER.cer` → Continue。
3. 先 `Try Ubuntu` 进桌面，确认显示、触摸板正常后再安装。
4. 语言简体中文，键盘 English (US)，时区 Shanghai。
5. **安装类型选「其他选项 / Something else」**，不使用"清除整个磁盘"。
6. 在 43.39 GB 未分配区创建 ext4 分区并挂载 `/`，**不格式化 ESP**，只把已有的 200 MB EFI 分区挂到 `/boot/efi`。
7. "安装启动引导器的设备"选整块硬盘 `/dev/nvme0n1`。

实际分区结果（`lsblk` 验证）：

| 设备 | 大小 | 文件系统 | 挂载点 |
|---|---|---|---|
| nvme0n1p1 | 200 MB | vfat | /boot/efi |
| nvme0n1p3 | 256.61 GB | ntfs | （Windows C:） |
| **nvme0n1p8** | **43.39 GB** | **ext4** | **/** |
| nvme0n1p4 | 626.66 GB | ntfs | （Windows D:） |

> 未单独划分 swap 分区，系统使用根分区下的 swapfile；可用 `swapon --show` 确认。

### 2.6 GRUB 启动菜单

重启后出现 GRUB 菜单，可选 `Ubuntu` / `Windows Boot Manager` / `UEFI Firmware Settings`，两个系统都能正常进入。

> **截图 1：Ubuntu 安装完成界面**
> ![Ubuntu 安装完成](images/01-ubuntu-install-done.png)

> **截图 2：双系统启动菜单（GRUB）**
> ![GRUB 菜单](images/02-grub-menu.png)

> **截图 3：Ubuntu 桌面**
> ![Ubuntu 桌面](images/03-ubuntu-desktop.png)

### 2.7 Ubuntu 基础配置

**联网**：本机无线网卡在 20.04 下无法驱动（见问题 3），改用手机 USB 网络共享临时联网。

```bash
# 确认已联网
ping -c 2 223.5.5.5
```

**换源**（清华镜像，focal）：

```bash
sudo cp /etc/apt/sources.list /etc/apt/sources.list.bak
sudo sed -i 's|http://.*archive.ubuntu.com|https://mirrors.tuna.tsinghua.edu.cn|g; s|http://.*security.ubuntu.com|https://mirrors.tuna.tsinghua.edu.cn|g' /etc/apt/sources.list
sudo apt update && sudo apt upgrade -y
```

**安装常用工具**：

```bash
sudo apt install -y git vim curl build-essential gdb
g++ --version
```

### 2.8 VSCode 安装与 C++ 环境

```bash
sudo snap install --classic code
code --install-extension ms-vscode.cpptools
```

> **截图 4：C/C++ 插件已安装**
> ![C++ 插件](images/04-vscode-cpp-plugin.png)

工程文件（`code/` 目录）：

| 文件 | 作用 |
|---|---|
| `hello.cpp` | 主程序 |
| `.vscode/tasks.json` | `g++ -g -Wall -std=c++17` 编译任务（Ctrl+Shift+B） |
| `.vscode/launch.json` | gdb 调试（F5） |
| `.vscode/c_cpp_properties.json` | IntelliSense 配置 |

编译运行：

```bash
cd ~/week1/code
g++ -g hello.cpp -o hello
./hello
```

> **截图 5：Hello World 运行结果**
> ![Hello World](images/05-hello-world.png)

### 2.9 Git 基本操作

```bash
git config --global user.name "你的名字"
git config --global user.email "你的邮箱"

cd ~/week1
git init
git add .
git commit -m "week1 submit"
git branch -M main
git remote add origin https://github.com/你的账号/你的仓库.git
git push -u origin main
```

> **截图 6：push 成功** ![git push](images/06-git-push.png)
> **截图 7：提交历史** ![git log](images/07-git-log.png)

### 2.10 Markdown 报告

本报告即用 Markdown 编写，覆盖标题、加粗、代码块、图片、有序/无序列表五类语法。

---

## 3. 遇到的问题与解决方法

### 问题 1：D 盘"可用压缩空间"只有 70 MB

- **现象**：D 盘 298.9 GB 可用，压缩卷界面却只能压 70 MB。
- **原因分析**：压缩量取决于卷末尾最后一个已分配簇；`defrag /A /V` 显示空闲被打散成 7587 块（最大 16.41 GB），`fsutil volume querycluster` 查到卷尾仍被《鸣潮》的 `pakchunk44-WindowsNoEditor.pak` 占用。固态上的"优化"只是 TRIM，不移动文件。
- **解决**：改为压缩系统盘 C：`Resize-Partition` 到 256.61 GB，腾出 43.39 GB 连续未分配空间，无需重启、无数据丢失。
- **收获**："剩余空间"不等于"可压缩空间"，限制来自卷尾的已分配簇。

### 问题 2：快速启动导致 NTFS 带脏位

- **现象**：Windows 关机实际是休眠，NTFS 未彻底卸载。
- **解决**：`powercfg /h off` + `HiberbootEnabled=0`，之后 Ubuntu 可正常挂载 Windows 分区。

### 问题 3：Ubuntu 20.04 无法使用无线网卡（核心问题）

- **现象**：进入 Ubuntu 后设置里搜不到任何 Wi-Fi，`ip link` 只有 `lo` 和有线网卡，`dmesg | grep iwlwifi` 无输出。
- **排查**：
  ```bash
  lspci -nnk | grep -iA3 -E 'Network|Wireless'
  # 8086:7740 Intel Wi-Fi 6E AX211，Kernel driver in use 为空
  ```
- **原因**：AX211 是 CNVi 集成网卡（`8086:7740`），Intel 官方要求内核 **5.14+**；而这个设备 ID 直到 6.12 才被 iwlwifi 正确支持。Ubuntu 20.04 的 GA 内核为 5.4，HWE 最高 5.15，均不含该 ID 与对应固件，因此**系统内根本不会生成 wlan0**，属于内核与硬件代差，不是配置错误。
- **临时解决**：用手机 USB 网络共享（或 USB 网卡）联网，`apt` 与 VSCode 安装不受影响。
- **长期方案**：升级到 Ubuntu 24.04 LTS（6.14 内核，实测该网卡可用），需与课程要求确认版本。
- **收获**：Linux 对硬件的支持是"内核版本 + 固件包"共同决定的，新硬件配旧发行版时，先查 Intel 的[内核支持表](https://www.intel.com/content/www/us/en/support/articles/000005511/wireless.html)再动手。

### 问题 4：安装后 GRUB 没有 Windows 项（预案）

- **原因**：`os-prober` 默认关闭。
- **解决**：`sudo apt install os-prober && sudo os-prober && sudo update-grub`。

---

## 4. 总结与心得

### 4.1 知识点总结

**（1）UEFI、GPT 与 ESP**
UEFI 把引导信息放在 FAT32 的 ESP 里，以 `.efi` 文件形式存在；GPT 自带备份分区表。双系统共存的关键是多个引导文件共享同一个 ESP，由固件启动项决定进入哪个系统。

**（2）NTFS 压缩卷的边界**
"可压缩空间"按卷尾最后一个已分配簇计算，与剩余空间总量无关。空闲碎片化或卷尾有大文件都会让可压缩量远小于预期。

**（3）GRUB 启动流程**
`UEFI → ESP 中 shimx64.efi → grubx64.efi → grub.cfg → 内核 + initrd`。GRUB 通过 `os-prober` 发现 Windows，分区变动后需 `update-grub`。

**（4）Linux 硬件支持**
驱动随内核发布，固件在 `linux-firmware` 包里。硬件比发行版新时，需要更高的内核版本，光"装驱动"往往无济于事——这是本次 Wi-Fi 问题的根因。

**（5）VSCode 的 C++ 工具链**
VSCode 只是编辑器：编译靠 `g++`（`tasks.json`），调试靠 `gdb`（`launch.json` 的 `cppdbg`），IntelliSense 靠 `c_cpp_properties.json`。

**（6）Git 的三个区域**
工作区 →（add）→ 暂存区 →（commit）→ 本地仓库 →（push）→ 远程仓库；`branch -M main` 统一主分支名。

**（7）Markdown 报告规范**
标题、代码块、图片、列表是最常用的四类语法；图片用相对路径，便于随仓库迁移。

### 4.2 心得

这次最大的体会是：**"有空间"和"能压缩"是两件事，"能装"和"能用"也是两件事**。前者靠 `defrag /A /V`、`fsutil querycluster` 这类工具一层层定位到卷尾的单个游戏文件；后者靠查 Intel 的内核支持表，才明白 Wi-Fi 不工作是 2025 年的网卡撞上 2020 年的内核，而不是设置问题。排错的关键是拿到证据，而不是反复试。

另外，双系统的风险点几乎都在"看不见"的地方：快速启动的脏位、Secure Boot 的 MOK、ESP 的复用、GRUB 的扫描顺序。准备阶段做扎实，安装过程反而很顺。

---

## 参考资料

- Ubuntu 20.04 下载：<https://releases.ubuntu.com/20.04/>
- Ventoy：<https://www.ventoy.net/>
- Intel 无线适配器 Linux 支持表：<https://www.intel.com/content/www/us/en/support/articles/000005511/wireless.html>
- Git 官方文档：<https://git-scm.com/book/zh/v2>
- Markdown 语法：<https://www.markdownguide.org/basic-syntax/>
