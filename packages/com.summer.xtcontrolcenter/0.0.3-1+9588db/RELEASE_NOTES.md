# XTControlCenter 0.0.3

## 新功能
- 无

## 改进
- 明确 `com.summer.xtcontrolcenter` 自宿主定位，与其他 CCSupport 模块生态兼容互通

## 修复
- 移除打包元数据中因内置 `XTTestModule` 被误追加的 `com.opa334.ccsupport` 强制依赖，实现真正零 `CCSupport` 依赖独立安装

## 升级与兼容性
- 最低系统部署版本保持 iOS 14.0，兼容 rootful / rootless / roothide 全环境；已安装 CCSupport 时继续幂等共存
