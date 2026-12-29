# 双轨记 · 2ndJot

**主线继续，灵感先记。**

[English](README.md#english) · [更新日志](CHANGELOG.md) · [参与贡献](CONTRIBUTING.md)

双轨记是一款 macOS 菜单栏速记工具。AI 还在跑上一个任务，你已经想到了下一条提示词。按 **⌃⇧Space** 记下来，钉成桌面便签，或存进 Obsidian。等准备好发给 AI 时，点右上角的星星，直接在原窗口整理提示词，再复制出去。

<p align="center">
  <img src="docs/media/optimizer-draft-zh-Hans.png" width="480" alt="快捷输入框里的口述草稿，要求先排查 CSV 导出范围，暂不改代码。星星按钮在右上角。"><br>
  <a href="#prompt-zh">看看这段口述整理后的样子 ↓</a>
</p>

> **[下载双轨记 v1.9.3](https://github.com/SinyveZ/2ndJot/releases/download/v1.9.3/2ndJot-1.9.3-arm64.zip)** · Apple Silicon Mac · macOS 13 或更新版本
>
> 这个版本可以按模型保存思考等级，也支持在原窗口优化提示词、用 ⌘Z 撤销和编辑 Markdown 待办。[安装说明](#build-mac) · [发布说明](https://github.com/SinyveZ/2ndJot/releases/tag/v1.9.3) · [源码](https://github.com/SinyveZ/2ndJot/releases/download/v1.9.3/2ndJot-1.9.3-source.zip)

## 为什么做双轨记

我在用 AI 做 vibe coding 时，AI 编程工具（harness）还在执行当前的任务，我的思路已经往前走了。有时是接下来想做的调整，有时是另一个方向的想法。

但这时我没法直接把它们发给 AI。它还在工作，或者我需要顾及额度限制，或是我的注意力有限，不足以同时推进多个工作。我需要先把这些想法记下来，等合适的时候再发给它。

所以我做了双轨记。当前任务继续跑，我按一下快捷键，把想法先记下来，存进 Obsidian，或留成桌面便签，稍后再整理或推进。

“双轨”就是这两条同时进行的线。一条是正在推进的工作，一条是先记下、稍后处理的想法。

<a name="prompt-zh"></a>

## 用星星整理提示词

上面的草稿里有一句很重要的话，“先别动代码”。点一下星星，双轨记就会在原来的输入框或便签里整理全文。下面的示例把这条限制放在开头，再用 Markdown 分开写清现象和排查顺序。

<p align="center">
  <img src="docs/media/optimizer-inline-zh-Hans.png" width="480" alt="原框优化示例，优化稿将 CSV 导出异常分成现象与排查顺序，并保留先不要改代码的要求"><br>
  <em>模拟回复示例，实际措辞由所选模型生成。</em>
</p>

1. **首次设置**　点快捷输入框或便签上的星星，进入 **设置 → 提示词**。选择 OpenAI、DeepSeek、Kimi、通义千问、智谱 GLM 或豆包，填入自己的 API Key，确认模型 ID 和思考等级，点 **保存并使用**。保存配置时不会发送请求。
2. **整理全文**　回到原窗口点星星。即使只选中一小段，也会把**当前窗口的全文**和[编辑规则](src/Resources/PromptOptimizer.md)发给选定的服务商。模型的任务是改写提示词。简短请求可以保留原样，复杂请求可用 Markdown 梳理目标、约束和核对方法。
3. **保留或撤销**　等待时点一下进度图标就能取消，继续打字也会取消并保留新输入。完成后可直接复制全文。按 **⌘Z** 还原原文，按 **⇧⌘Z** 重做。

从 1.9.3 起，**思考等级**随模型 ID 变化。支持低档的模型初次选低。双轨记按服务商和模型分别保存选择，切回来会恢复上次保存的档位。无法识别的 ID 使用模型默认设置。

想先对照两个版本，可以在 **设置 → 提示词 → 优化结果** 勾选 **替换前在新窗口预览**，立即生效。在[预览窗口](docs/media/optimizer-preview-zh-Hans.png)可以切换原文和优化稿，单独复制优化稿，或确认后替换原文。

日常速记、保存、便签和复制在本机完成，无需 API Key。密钥按服务商保存在这台 Mac 的钥匙串中。使用星星前请去掉敏感信息，API 费用与数据保留取决于服务商。Obsidian 同步和输入法的语音服务由它们各自控制。

<details>
<summary>查看提示词设置和预览开关</summary>

<p align="center">
  <img src="docs/media/optimizer-effort-zh-Hans.png" width="560" alt="提示词设置。优化结果中的替换前在新窗口预览默认未勾选。">
</p>

</details>

[优化原则与改写实例](docs/PROMPT_OPTIMIZATION.md) · [隐私说明](SECURITY.md)

## 快捷输入与桌面便签

| 想做什么 | 怎么做 |
| --- | --- |
| 随手记一句 | 按 **⌃⇧Space** 或左键点菜单栏图标。沿用当前输入法，也能用它的语音输入。 |
| 直接新建便签 | 按 **⌃⇧K**，原快捷框的草稿会保留。可以同时打开多张便签。 |
| 把草稿留在桌面 | 点图钉。拖动左上圆点移动便签，拖动右下角调整大小。内容、位置、尺寸和置顶状态自动保存。 |
| 发给其他应用 | 点右上角两张叠放的纸，复制当前窗口的完整 Markdown 原文。只想复制选区时按 **⌘C**。 |
| 存进笔记库 | 快捷框按 **回车** 或点软盘。便签按 **⌘↩** 另存，原便签保留。关闭便签时也可以选择另存。 |

重启后，贴着屏幕边缘的便签也会回到原位。断开显示器后，如果拖动点完全离屏，便签会暂时移到可见区域。只要没移动或缩放它，接回显示器再打开双轨记，仍会按原位置恢复。

## 用 Markdown 做待办清单

<p align="center">
  <img src="docs/media/optimizer-sticky-dark.png" width="420" alt="桌面便签里的周末清单，第一项已勾选">
</p>

在任一窗口输入 `- [ ] 买牛奶`，或选中几行按 **⌘L** 转成清单。点击方框或在待办行按 **⌘L** 切换完成状态。按 **⌘Z** 撤销。换行会续写下一项，在空待办上换行会结束清单。

标题、粗体、斜体、删除线、代码、引用、列表和链接会随输入显示样式。右键选择 **显示 Markdown 原文** 可编辑全部标记。勾选会写入 `- [x]`。另存的文件保留当时的内容，之后勾选便签不会改动旧文件。

## 开始使用

<a name="build-mac"></a>

**安装 v1.9.3**　[下载 Apple Silicon 安装包](https://github.com/SinyveZ/2ndJot/releases/download/v1.9.3/2ndJot-1.9.3-arm64.zip)，适用于 macOS 13 或更新版本。升级前先退出旧版。解压后将 `2ndJot.app` 拖入“应用程序”文件夹。安装包未经 Apple 公证，若首次打开被 macOS 拦截，可参考 [Apple 官方说明](https://support.apple.com/zh-cn/102445)。

[SHA-256 校验值](https://github.com/SinyveZ/2ndJot/releases/download/v1.9.3/2ndJot-1.9.3-SHA256SUMS.txt) · [发布说明](https://github.com/SinyveZ/2ndJot/releases/tag/v1.9.3) · [历史版本](https://github.com/SinyveZ/2ndJot/releases)

**从源码构建**　准备好 clang、macOS 26 或更新的 SDK 和 Python 3。[下载 v1.9.3 源码](https://github.com/SinyveZ/2ndJot/releases/download/v1.9.3/2ndJot-1.9.3-source.zip)并解压，在项目根目录运行以下命令。更多细节见[构建说明](docs/DEVELOPMENT.md)。

```sh
./build.sh
open /private/tmp/YinSu-build/2ndJot.app
```

**第一次打开**　右键点菜单栏图标，在 **设置 → 通用 → 保存位置** 选择 Obsidian 库或库内文件夹。只用便签可以跳过这一步。按 **⌃⇧Space** 打开快捷框，按 **Esc** 或再按一次快捷键退出。

- 快捷框默认回车保存、Shift + 回车换行。在 **设置 → 通用** 可互换这两个操作。便签始终用回车换行。
- 两组全局快捷键都可以改。录制便签快捷键时按 Delete 可以停用它。输入框和便签的玻璃外观可以分别设置。
- 界面默认跟随系统。在 **设置 → 通用 → 界面语言** 随时切换简体中文或 English，无需重启。

## 反馈与贡献

欢迎在 [Issues](https://github.com/SinyveZ/2ndJot/issues) 分享使用感受或反馈问题。提交修改前请阅读[贡献指南](CONTRIBUTING.md)。

[MIT 许可证](LICENSE)
