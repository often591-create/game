# 離線逐像素比對

在 Linux 用 Mesa llvmpipe 執行真正的 `renderer.cpp` 和著色器，含光追。固定時鐘，相同輸入產生相同輸出。用來找畫面退化與 Vulkan 用法錯誤，**耗時不代表手機幀率**。

需要 g++、python3、numpy、pillow、glslc、libvulkan-dev、mesa-vulkan-drivers（25.2 測試過）和 vulkan-validationlayers。

```bash
git worktree add /tmp/v20 v0.20
bash Tests/Host/build.sh /tmp/v20 /tmp/old && bash Tests/Host/build.sh . /tmp/new
for v in old new; do /tmp/$v/host /tmp/$v/assets /tmp/img_$v 1056 480 1 0 0 3 5 5:18:2; done
python3 Tests/Host/compare.py /tmp/img_old /tmp/img_new 1056 480
```

參數依序為資產目錄、輸出前綴、寬、高、光追、按鍵旗標，之後是「出發點:整點:天氣」。環境變數：`VAL=1` 開驗證層，`WARM` 每景幀數，`BENCH=幀數` 跑實測，`MODES=1` 掃過相機、車庫、拍照、巡遊與計時賽，`RES=1` 測試畫面重建後的進度，`GPU=1` 印出計時欄位。

llvmpipe 切換管線時會遺失部分 push constants，`main.cpp` 在每次綁定後重送。這是測試外殼的處理，不在遊戲程式內。
