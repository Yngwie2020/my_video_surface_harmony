import { hapTasks } from '@ohos/hvigor-ohos-plugin';

// entry 模块 hvigorfile。
// hapTasks 表示当前模块产物是 HAP，和 entry/src/main/module.json5 中
// "type": "entry" 保持一致。根工程的 appTasks 会调度到这里。
export default {
  system: hapTasks,
  // 当前没有自定义构建插件，保持空数组。
  plugins: []
}
