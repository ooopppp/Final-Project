# 開發與學習紀錄

此檔持續記錄設計、問題、修正、測試與 AI 使用情況，供最後撰寫根目錄的 `report.pdf` 使用。目前不是完成版報告。

## 2026-11-30：里程碑 0（骨架與 QUIT）

### 接手時的狀態與規格來源

- 分支為 `main`，本機沒有既有修改；本機 HEAD 與查得的遠端 main 都是 `6edcc3e`（Initialize final project）。
- 已追蹤 `.gitignore`、官方 `README.md`、官方 `Makefile`。本機另有被忽略的 `assignment.pdf`、`checker.c`、`tests/P01`～`P10`，不是遺失。
- 未找到專案或上層目錄的適用 `AGENTS.md`；尚無學生程式碼。
- 已完整閱讀 PDF 共 10 頁（含 Appendix A、B）、README、Makefile、checker，以及全部公開測資的輸入、預期 stdout、進貨檔與預期 SAVE 檔案。
- PDF 與接手摘要沒有規則衝突。PDF 的截止日期為 12/11 23:59，Demo 暫定 12/15；年份依本次課程情境採 2026，Demo 詳細時間仍待課程公告。

### 必要規格備忘

- 只能用 C 與標準函式庫，至少 2 個 `.c`、1 個 `.h`，不得 include `.c`。商品與各商品批次必須使用 `malloc` linked list；批次用完立即移除並釋放，結束前釋放全部動態記憶體。
- Makefile 僅允許改 SRCS、HDRS；現有內容已正確列出 `main.c store.c` 與 `store.h`，本輪保持原樣。`checker.c` 自帶 main，單獨編譯。
- ID 長度 1～15，區分大小寫並依 ASCII 排序；名稱長度 1～31，包含前後或全部空白的名稱也要原樣保留。
- 每行最多 128 個字元（不含換行）；輸入指令、格式、參數數量與範圍保證合法。價格／成本 1～10,000；批次及購物車單品累計數量 1～1,000；最多 100 商品、10 個開啟的購物車、1 組促銷。
- 促銷 N 為 1～100、P 為 1～99；批次 ID 全系統共用，自 1 遞增，最大 1,000,000。下一個 ID 最大 1,000,001。所有數量、金額及公式中間結果保證能放入 32-bit integer，利潤可為負。
- IMPORT 每行建立獨立批次，不能合併；只增加庫存，不增加營收或成本。新商品未定價；售完商品仍留在目錄。進貨檔最後一行可沒有換行。
- ADD 先檢查購物車、再檢查商品；輸出加入後的累計數量，不檢查價格／庫存、不預留庫存。
- CHECKOUT 採結帳當下的價格、促銷與庫存。依商品 ID 順序逐項先檢查價格、再檢查庫存；遇到第一個錯誤就停止。必須全部檢查通過後才能扣庫存。成功或失敗都關閉原購物車；失敗不動庫存與金額。
- 促銷只有一組，新的取代舊的；A 數量達 N 時，B 全行以 P% 計價。小計用 `(price * qty * P + 50) / 100`，先算整行再四捨五入；無折扣用 P=100，但不印 `*100%`。
- 銷售先按 FIFO 扣庫存、計算 COST，再發贈品。TOTAL 每滿 1,000 元有 1 件；每次從已定價且有庫存的商品中重選「售價減最舊批次成本」最小者，相同時選 ID 最小者，可選到負差額。
- 贈品逐件 FIFO 扣庫存，不增加營收、不觸發促銷或更多贈品。沒有送出任何贈品印 `GIFT none`；若還欠贈品再印 `GIFT_SHORT <count>`。PROFIT = TOTAL - COST - gift cost。
- 錯誤只有規定的一行：`ERR NO_PRODUCT`、`ERR NO_CART`、`ERR NO_PRICE`、`ERR INSUFFICIENT <pid>`、`ERR FILE_OPEN`。失敗維持原狀，CHECKOUT 關閉購物車是例外。
- stdout 每行結尾都要換行，不印提示、選單或空白行；明細行與批次行開頭恰為兩個空格。QUERY 可以顯示 stock=0；REPORT 只列有庫存商品，含未定價者。
- Appendix A 固定順序為 NEXT_BATCH、PRODUCTS、PROMO、TOTALS、BATCHES，五個 header 不能省略。商品按 ID 排序（含售完商品），未定價用 -1；名稱獨立一行保留空白。批次按商品 ID、再按 FIFO 排序，只保存正庫存批次。
- SAVE 不存購物車、指標或計算出的 profit；保存原本的下一個批次 ID，不能從剩餘批次倒推。SAVE 不改系統狀態；成功 LOAD 取代資料並關閉所有購物車。檔案打不開時資料及購物車都保持原狀。LOAD 檔案保證完整合法，但最後一行可能沒有換行。
- Appendix B 重點：刪頭節點先保存舊指標、把 head 移到 next、空串列時清空 tail，最後 free 舊節點。清除兩層串列時先 free 內層，再 free 外層；不能在 free 後讀 next。
- 最終公開 repo 根目錄要有全部程式 `.c`／`.h`、官方 Makefile、`report.pdf`，在 E3 提交連結。公開測資／隱藏測資／報告／Demo 各為 30%／30%／20%／20%；報告必須如實交代 AI 使用與驗證。

### 架構與本輪程式

| 檔案 | 本輪工作 | 後續方向 |
| --- | --- | --- |
| `main.c` | 用 fgets 逐行讀 stdin，呼叫 store_execute_command，收到停止訊號後 return 0 | 保持為輸入與程式生命週期入口 |
| `store.h` | include guard 與跨檔案函式宣告 | 隨功能加入資料型別及公開函式 |
| `store.c` | 解析命令，QUIT 印 BYE 並回傳 0 | 商品／批次操作、查詢報表；之後依需要再拆檔 |
| `scripts/test_quit.py` | 用 subprocess 檢查 stdout、stderr、return code 與逾時 | 每階段保留為回歸測試；不是作業程式依賴 |

`main` 的 `char line[131]` 是自動儲存期的字元陣列：128 個內容字元 + 最多 CRLF 兩字元 + 字串結尾 `\0`。`fgets` 成功時傳回指標，讀到 EOF 則傳回 NULL，迴圈結束。

呼叫 `store_execute_command(line)` 時，陣列轉成指向第一個字元的指標。`const char *line` 表示函式透過此指標只讀原字串；沒有複製整個陣列，也沒有取得必須 free 的記憶體。函式中的 `command[16]` 用 `%15s` 限制最多讀 15 字元，留下 `\0` 的空間。`strcmp(...) == 0` 代表字串相等；`puts("BYE")` 自動加換行。

`store_execute_command` 的 0／1 是「停止／繼續讀取」訊號；`main` 的 return 0 才是作業系統收到的成功結束碼。`store.h` 讓 main 在編譯時知道函式的參數與回傳型別，Makefile 把兩個 `.c` 一起編譯連結。

本輪沒有商品、批次或購物車物件，也沒有 malloc，因此不需要 free。除了 QUIT，其他功能尚未實作；目前會忽略其他命令，不代表符合其規格。

下一階段的預定串列如下（本輪尚未加入這些 struct）：

```text
store.products -> Product A -> Product B -> NULL
                     |             |
                  batches       batches
                     v             v
                  Batch 1       Batch 2 -> Batch 3 -> NULL
                  head/tail      head       tail
```

商品依 ID 排序，每個商品保留 batches 的 head／tail，批次按進貨順序接到尾端。這能直接依序輸出商品並由頭端進行 FIFO。Store 屆時保存商品串列、下一批次 ID 與累計值；購物車及促銷在各自階段加入，不先建立用不到的欄位。

### 測試方式與結果

| 實際執行 | 結果 |
| --- | --- |
| Windows `mingw32-make`（GNU Make 4.4.1、MSYS2 GCC 15.2.0） | 成功；官方命令 `gcc -std=c11 -Wall -Wextra main.c store.c -o inventory -lm`，沒有編譯警告 |
| `python scripts/test_quit.py` | 5/5 通過：LF、CRLF、QUIT 最後無換行、QUIT 後不再處理另一行、空 EOF；逐例確認 return code 0、完整 stdout 與空 stderr |
| `gcc checker.c -o checker` | 成功；checker 單獨編譯，未加入 SRCS |
| `./checker.exe --brief` | 0/10；所有公開題都需尚未實作功能，第一行即不同。P01／P07／P08 預期 SAVE 檔未建立；不是公開測資已通過 |
| Linux 嘗試：在 `runs/linux-smoke` 放本輪原始碼、原 Makefile 與自訂測試副本，再用既有 Ubuntu-26.04 WSL 執行 | 已進入 Linux x86-64，但 `gcc: not found`，編譯與 Linux 測試尚未執行；尚不能宣稱 Linux 驗證通過 |
| 官方檔案保全 | PDF、checker、README、Makefile 的 SHA-256 與開始時相同；未修改 tests 或預期答案 |

官方測試失敗是本里程碑的已知範圍，不以修改答案或補寫後續功能來掩蓋。自訂測試的「QUIT 後仍有輸入」與「空 EOF」是健全性檢查，超出官方最後一行一定是 QUIT 的保證。測試腳本只使用 Python 標準函式庫，作業主程式仍只使用 C 標準函式庫。

官方 checker 在 `runs/Pxx` 執行程式，比對 `expected_output.txt` 與 `expected_files/`；只正規化 CRLF／LF，不忽略空格、缺少換行或額外內容。亦檢查正常結束且回傳 0。若有 `input_2.txt` 可在同一資料夾再跑新程序，但目前公開包沒有第二次執行的檔案。Windows checker 沒有時間限制；本輪自訂測試每例限制 5 秒。

### 問題、修正與 AI 使用

- 閱讀時確認一般檔案搜尋會略過 gitignored 官方資料；改成包含忽略檔的列舉，沒有覆蓋或重新下載官方資料。
- 系統 Python 沒有 pypdf，改用 Codex 內建 Python；再用 UTF-8 輸出避免 Windows cp950 無法顯示 PDF 字元。已抽取全部頁面文字並檢視全部 10 頁渲染圖，這些只影響閱讀工具，不改作業程式。
- Linux 環境預先檢查發現已有 WSL，但 Ubuntu 尚無 gcc。保留 Windows 已完成的驗證；後續 Linux 驗證前需準備 gcc／make，並重跑正式編譯和測試。本輪沒有安裝或變更系統工具鏈。
- 提交前發現 store.c 的兩個 if 已改為大括號另起一行；保留當下排版，只清除行尾空白，再重新編譯與執行測試。
- 本輪由 Codex 協助閱讀規格、規劃、撰寫全部初始骨架／自訂測試／本紀錄，並操作編譯與測試。這些程式是 AI 生成的初版，不應在報告中寫成學生獨立完成。學生尚待自行閱讀、執行並解釋。
- 實際採用：逐行輸入、跨檔函式宣告、最小命令分派。尚未實作 linked list、結帳或存讀檔，不能宣稱已驗證其正確性或記憶體安全。

### 更新後排程（Asia/Taipei）

| 日期 | 目標與驗收 |
| --- | --- |
| 11/30 | 本輪骨架與 QUIT、編譯、自訂測試、commit／push；停在此里程碑供學生理解 |
| 12/1～12/2 | IMPORT、PRICE、QUERY、REPORT、記憶體釋放；P02 |
| 12/3～12/4 | CART、ADD、基本 CHECKOUT 與 FIFO；P03、P04、P10，重跑 P02 |
| 12/5 | PROMO 與小計四捨五入；P05 及之前測資 |
| 12/6 | 贈品選擇、FIFO、短缺；P06 及之前測資 |
| 12/7 | SAVE／LOAD、完整錯誤處理；P01、P07、P08、P09，全部 P01～P10 通過 |
| 12/8～12/9 | 自訂邊界測試、Linux fresh-copy 編譯與記憶體檢查、報告初稿 |
| 12/10 | 完成 report.pdf、最終回歸與公開 repo 檢查、E3 提交 |
| 12/11 | 緩衝；23:59 為硬性截止，不接受遲交 |
| 12/12～12/14 | Demo 練習：程式分工、指標、free、錯誤順序與修改規則 |

每個完成且驗證的階段建立 commit 並 push main；每次修改重跑先前通過測資。公開測資完成後，補測錯誤順序／失敗狀態、FIFO 刪空再進貨、贈品重選與 tie-break、存讀檔保留名稱空白／下一批次 ID／關閉購物車／最後無換行等案例。

## 2026-12-02：第 1～3 小步（資料型別）

- 合作方式已調整為學生寫程式，Codex 拆解步驟、說明概念、協助 debug 與驗證；不由 Codex 直接完成後續實作。
- 學生在 `store.h` 完成 `Batch`、`Product`、`Store`。商品用 next 串接，每個商品以 head／tail 管理批次；Store 保存商品串列入口及全系統下一批次 ID。
- Codex 提供欄位與型別建議，指出匿名 struct 的自我參照問題及 Product 拼字錯誤，由學生修正；本次提交操作未改寫學生的 C 程式碼。
- VS Code IntelliSense 曾對合法 Batch 宣告顯示型別錯誤，重建資料庫未消失。診斷顯示使用正確 GCC 及 C 模式，但標準為 gnu23／C23，與 Makefile 的 C11 不同。學生把 IntelliSense 改為 c11 後回報紅線消失；未進一步證明擴充套件內部原因。
- 實際執行 `mingw32-make`：成功，沒有警告；`python scripts/test_quit.py`：5/5 通過。`git diff --check -- store.h` 提示 next_batch_id 宣告行有行尾空白，保留學生排版，未影響編譯。
- 本次只提交型別定義與此紀錄。main.c 的排版修改及本機 .vscode 設定未納入此階段。
- 尚未建立節點，沒有 malloc／free；初始化、IMPORT、QUERY 等功能仍未實作。本次未重跑尚未通過的 P01～P10，也未重新驗證 Linux。
- 下一小步為學生實作 `store_init`：products 設為 NULL，next_batch_id 設為 1，再接入 main。
