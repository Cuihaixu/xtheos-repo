# XTControlCenter 0.0.2

## 新功能
- 新增 `Modules` 目录与 plist 的 vnode 自动监听与 250 ms 防抖热刷新，安装、修改或卸载声明式开关无需手动通知或 Respring
- 支持跨插件通用声明式 Bundle ID 的生成包装归属记录与卸载自动清理，同时保护系统及第三方原生控制中心模块

## 改进
- `XTCCModuleEngine` 区分系统只读模板目录与 `SpringBoard` 沙盒可写托管目录（回退至 `Caches/com.apple.springboard/XTControlCenter/Bundles`），跨目录通过绝对路径软链复用 `XTTestModule`
- 模块仓库元数据热更新后自动通知 `CCSModuleSettingsProvider` 观察者并按可写托管目录去重，配置变更时解绑旧偏好域

## 修复
- 修复 `SpringBoard` 沙盒拦截写入 jbroot 目录导致已有 `XTCC_*.bundle` 被标为 `inactive` 并从控制中心全部移除的问题
- 为 `XTTestModule` 补齐 `-framework xtheos` 静态链接，解决运行期 `dlopen` 报错 `symbol not found in flat namespace '_xtheos_jbroot'`

## 升级与兼容性
- 最低系统部署版本保持 iOS 14.0，兼容 rootful / rootless / roothide 全环境
