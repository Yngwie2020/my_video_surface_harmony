import { appTasks } from '@ohos/hvigor-ohos-plugin';

// 工程根 hvigorfile。
// appTasks 表示这里是“应用工程”级构建入口，Hvigor 会从 build-profile.json5
// 读取 products/modules，并继续下钻到 entry 模块执行 hapTasks。
export default {
  system: appTasks,
  // 预留自定义插件位置。当前教学工程不需要扩展 Hvigor 行为，保持空数组即可。
  plugins: []
}
