# 双轨记安全与隐私 · 2ndJot Security

请勿在公开 Issue 附上真实笔记、账号凭据、完整私人路径或输入法配置。

若仓库已启用 GitHub 私密漏洞报告，请使用 **Security → Report a vulnerability**。该功能必须由维护者在公开仓库中另行启用；仅有此文件并不代表它已经启用。

如果没有私密报告入口，可先提交不含细节的 Issue，询问维护者的私下联系渠道。请不要公开漏洞利用细节或个人数据。当前为个人维护，暂不承诺响应时限或长期版本支持。

Please avoid posting notes, credentials, private paths, or input method configuration in public issues. Use **Security → Report a vulnerability** if private vulnerability reporting is enabled. If unavailable, open an issue asking for a private contact without disclosing details. There is no guaranteed response time or long-term support policy yet.

笔记和草稿保存在本机文件中，未额外加密。输入法与 Obsidian 的联网和同步不由双轨记控制。报告行为时请区分双轨记、输入法与 Obsidian。

## 可选的提示词优化 · Optional prompt optimization

配置后点星星会将当前窗口全文、固定编辑规则、模型 ID 和适用的思考参数直接发到所选服务商的 HTTPS 接口，API Key 仅用于该服务商的请求认证。没有自动优化、对话历史、工具调用或读取其他笔记的步骤。请求禁止重定向。密钥按服务商保存在本机钥匙串，可在设置中删除。优化偏好记录服务商、模型 ID、各模型的思考等级和是否预览，请勿将密钥填入模型栏。

发出前移除敏感信息。默认直接替换当前窗口的正文，按 ⌘Z 撤销。可在设置中开启替换前预览。取消会阻止本次结果写回，已送达的内容无法撤回。账户计费和数据保留由服务商决定。模型可能改错要求，使用前请核对。若泄露密钥，请在服务商后台撤销并更换。

After setup, clicking the stars sends the entire current editor, editing rules, model ID and any applicable reasoning parameters over HTTPS to the selected provider. Keys are stored per provider in macOS Keychain and can be removed in Settings. Keep keys out of the model field. Requests have no tools, redirects or conversation history. Remove sensitive text first. Revisions replace the current text by default. Press ⌘Z to undo or turn on preview in Settings. Canceling cannot recall a request that reached the provider. Provider billing and retention terms apply. Review the revision before using it. Revoke and replace any exposed key with your provider.
