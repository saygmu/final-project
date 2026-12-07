自訂功能的單獨測資（每個資料夾只測一個新指令）

  H01  SHOW    空車、沒定價、促銷、SHOW 不改庫存、SHOW 後結帳金額一樣、結帳後車不存在
  H02  REMOVE  刪頭、刪中間、刪尾、刪唯一一項、NOT_IN_CART、NO_CART、刪掉後再加回來
  H03  COUPON  剛好滿額、差 10 元、BAD_COUPON 三種、NO_CART、覆蓋舊券、
               結帳失敗車關掉後同名新車沒有券、折到 0 元、折後不夠 1000 不送贈品
  H04  TOP     TOP none、同分照 ID、贈品不算、n 比商品少、結帳失敗不算、LOAD 後歸零

放在專案根目錄的 mytests\ 裡，編譯後在專案根目錄執行：

  mingw32-make
  checker.exe --tests mytests          全部跑
  checker.exe --tests mytests H03      只跑 COUPON

還沒寫的功能會 FAIL，正常。每個資料夾的 expected_output.txt 是答案，
想先自己想的話，跑完 FAIL 再看 checker 印的第一行不同。
你的輸出會存在 mytests 旁邊的 runs\ 資料夾。
