# 共用入力フォームのAppKit窓

`NativeEntryDialog` の窓と親子関係をAppKitへ移した。製品のタイトルバーを使うフォームとmacOSのタイトルバーを使うフォームを同じ窓クラスで扱う。フォームが持つReskia・AppKitの入力と、親に渡す確定・取消しは既存の処理を使う。[共用フォーム](../../apps/desktop/src/appearance/NativeEntryDialog.h) · [AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行は `7050d4bc…`。署名展開候補の実行ファイルは `538965c064422e2f35645eeef06474b1f1a97aad046d2561e7c2faf584b51449`、ZIPは `41814594bb5fdfdb8ed22982c68d0da9ff10ecc479a5a8ce00f618fa398a9eca`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料406ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-entry-shells-2026-12-03.tsv)

- 英語2×でNew ProjectのTabとShift+Tab、取消しと診断PNGを確認した。日本語1×で初回描画失敗から復旧し、実IMEでの編集中の取消しとEscで元のProjectに戻ることを確認した。終了後に入力ソースと2×を復元した。Add Bookmarkでは英語2×で名前を確定して保存し、別起動から以前の4枠と新しい3枠を切り替えた。
- 英語2×でContainer ReferenceのDesign／Runtime／Cache、重複警告と取消し、履歴・保存・別起動を確認した。Wave Streamingで読込み方式と数値を変更し、再度開いた値と先行に全バイト一致したWVPを確認した。
- 英語2×でAudioPathのInsert New Effectを開き、一覧・入力・OKの無効と有効、Tab、Escと診断PNGを照合した。空の効果名の警告を閉じた後、Paletteの項目からReturnで開き直す操作は先行と候補の両方で名前欄にフォーカスが戻り、フォームが開かなかった。この経路の修正を次の候補に引き継いだ。
- Export Audioで長い書き出しを取り消し、同じ起動から0〜3072 tickの書き出しを完了した。範囲WAVは先行と全バイト一致し、ステレオ16-bit・48 kHz・96000フレームだった。
