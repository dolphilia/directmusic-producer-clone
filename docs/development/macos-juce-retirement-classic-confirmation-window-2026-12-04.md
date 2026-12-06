# 共通確認のAppKitモーダル

未保存の文書、参照Projectの閉鎖、実行用の既定出力先、WAV／MIDI収録先の置換に同じ `ClassicMessageWindow` を使う。確認の順序、選択値と既定ボタンを既存の処理に渡し、Tab・Shift＋Tab、Return・Space、Esc、ボタン名の先頭文字をAppKitで処理する。標準の各入口はAppKitのモーダルとAXを使う。[共用窓](../../apps/desktop/src/appearance/ClassicMessageWindow_mac.mm) · [製品の入口](../../apps/desktop/src/Main.cpp)

署名済み展開候補のarm64実行ファイルのSHA-256は `d38dce26fe17a48e6115052af9a4c76ca5919eaa3c62429f8cad409d973faeb1`、ZIPは `8f674cf9a908fb3963dfd975f1ddbde2f99a33371c1141ab745c55b2aaa210f1`。標準Releaseの160件と比較構成の159件のCTestが通過した。再リンクと配布候補の実行コードは一致した。通知窓と描画専用55オブジェクトのJUCEヘッダー参照は0件、通知窓の未解決JUCEシンボルも0件。標準リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力だった。[署名候補とCTest](../../local/juce-retirement-dec01/appkit-classic-confirmation-signed.CkGaSN/) · [リンク監査](../../local/juce-retirement-dec01/appkit-classic-confirmation-signed.CkGaSN/linkage/linkage/summary.json)

`Batch Study.pro` のVelocityを85へ変更して文書を閉じると、Cancel・Save・Discardがこの順で出た。クリックと既定のReturnで取り消し、TabでSaveに移った後もEscで取り消せた。Save後のSGPは先行候補と全バイト一致し、別起動で復元した。英語2×の窓は `(474,358)` の423×150 ptで、ボタン座標と253,800画素が先行と一致した。同じEV2785で2×→1×→2×へ変更して障害から復旧した後も全画素一致した。日本語1×では初回描画失敗から復旧し、TabとReturnでDiscardを選び、編集窓を閉じてProject一式を保持した。診断PNGは英語2×で846×300 px、日本語1×で423×150 px。Aboutも英語2×で先行と436,160画素が一致した。[英語の確認・倍率往復](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/final-en-2/) · [日本語での破棄と復旧](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/final-discard-ja-1/) · [Aboutの回帰](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/notice-regression-en-2/)

`FarmGameProject.pro` のToolGraphを別フォルダーへ実行用保存した。Escで取り消すと出力が作られず、Noを選ぶと指定先のみに106バイトの `RIFF DMTG` が生成された。SHA-256は既存の独立照合結果と同じ `3e89d4eb445ba94f69b49c3bcfd912497503cd6dd53b9bfef9e2c162a3812713`。設計用Project一式も全バイト一致した。[実行用の既定出力先](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/final-runtime-en-2/)

`RefAway.pro` を参照として先に開き、`RefHome.pro` の保存済みCallerを開いた。参照の閉鎖確認に `D-AwayExact.sgp` が表示され、既定のNoではリンクを保持し、Yesでは参照を閉じた。両Projectのファイルは全バイト一致した。長いパスの警告は先行の502 pt（実行用保存）と598 pt（参照の閉鎖）に対して両方1344 ptで開いたため、幅は次の確認窓候補で追試する。[参照Projectの閉鎖](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/final-reference-resolved-en-2/) · [先行の実行用保存](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/prior-runtime-en-2/) · [先行の参照Project](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/prior-reference-en-2/)

`Path Designer Proof.pro` でWAVの出力先を選んだ後、同名の試験WAVを置いた。Replace WAV capture?をEscで閉じると試験WAVを保持し、Replaceを確定した場合はMix Outputを収録してファイルを置き換えた。48 kHz、ステレオ16 bitの111,104フレームに非ゼロPCMがあり、Core Audioの期限超過・外部callback欠落・ルーティング欠落・収録欠落は各0件。自然終了後の最終ブロックのピークは0だった。MIDI収録は同じ置換関数を使い、この候補ではWAVの入口を実行した。[WAV収録と監視ログ](../../local/juce-retirement-dec01/appkit-classic-confirmation-proof.CCOvE6mi/final-capture-en-2/)

候補264件と検証資料765件をCT2000X8へ保管し、全件のハッシュと展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-classic-confirmation-window-2026-12-04.tsv)

長いパスを折り返した警告は次候補で再試験した。[折返し後の実行用保存と参照の閉鎖](macos-juce-retirement-project-action-confirmation-2026-12-04.md)
