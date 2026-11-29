# AppKitが所有する浮動Propertiesの比較

`PRODUCER_APPKIT_WINDOWS=1` で、共有Propertiesをメイン窓に属するAppKitの `NSWindow` として開く。パネルの位置、サイズ制限、タイトル、表示と閉鎖をAppKitで扱い、既存のプロパティ編集、コマンド、IME、文書へのフォーカス復帰を埋め込みビューから使う。通常構成と同じ設定項目に窓の位置・寸法を記録する。[AppKitウィンドウ](../../apps/desktop/src/appearance/AppKitWindow_mac.mm) · [移行計画](../plans/macos-reskia-rendering-migration-plan.md)

初回候補は、タイトルバーを表示した時点で入力欄とアクセシビリティ要素を失った。`DocumentWindow` が表示時に揃えるpeerのスタイルフラグで埋め込みビューを作り、親関連付けを保持するよう修正した。その後、同じ条件で入力欄の描画、タブ操作、入力と保存を採り直した。

## ビルドと比較入力

通常構成とReskia試作構成のarm64 Releaseを再構築し、CTestは各159/159。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/appkit-properties/`。修正後の実行ファイルSHA-256は `24310e0b87a2c37a105501266057385f104b08d8845cf76099bcd3a8c7b5ee03`。`fixed-appkit/` と `fixed-juce/` は、同じ候補、900 pt幅・Retina・日本語、Reskia共通部品有効で比較した。入力の `Capture Notes.sgp` は第2段階のコピーと同じ `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2`。両方式の起動時のメイン窓の内容画像 `start.png` は全バイト一致した。

## 実機操作

- Propertiesの［情報］→［ループ］→［セグメント］を選び、Tabで名前欄へ移ると既存名が選択され、キャレットが表示された。ABCから日本語入力へ切り替え、`nihongo` とSpaceで「日本語」を表示。さらにSpaceと下矢印で「にほんご」へ移動した。Escを2回送り、改めて入力してSpace、Returnを2回送り、同じ名前「日本語」を確定した。入力ソースは確認後にABCへ戻した。
- ネイティブの閉じるボタンで元のエディターに戻り、Command+Sで保存。続けてCommand+A／Xを送ると対象のSGPに変更済みマークが付き、Command+Zで消えた。両方式で同じショートカットとフォーカスの復帰を確認した。
- AppKit側の別起動で、名前欄の「日本語」と窓の内容領域 `(507,183,410,382)` ptを復元した。タイトルバーのズームボタンで `(507,108,780,900)` ptに拡大し、もう一度押して元に戻った。`reopened.json` と `zoomed.json` はこのときの値を記録している。別起動のメイン窓の `reopened.png` は両方式で全バイト一致した。

## 保存と確認範囲

保存SGPは両方式で全バイト一致し、SHA-256は `6ded779aa73db68f8ec44fcb4220341d326a047b56b7b052f3b26fc42c276c24`。独立したRIFF検査では `DMSG/UNFO/UNAM` だけが変わり、値は「日本語」。音符とCCは入力と同一だった。`runtime.log` と `reopened.log` で、AppKitのメイン窓・Propertiesと、Sequence・タブ・タブ列のReskia実行を確認した。

名前欄内の変換文字と選択範囲を確認した。macOSが別に表示する候補一覧の座標は未確認。AppKit側で入力メソッドのmach portに関するログが1件あり、今回の変換、確定、保存と別起動は成立した。音声コールバックはこのケースの測定対象外。

## Wave項目・Wave Trackの専用Properties

Wave用の浮動窓にも親付きのAppKit窓を使う。内容の切替に伴う窓の寸法と、角のドラッグによる位置変更は専用窓からAppKitへ渡す。通常構成とReskia試作構成のarm64 Releaseを再構築し、CTestは各159/159。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/appkit-wave-properties/`。候補の実行ファイルSHA-256は `b01ac393dc32127d63b9dbfd29bcd25c280bbd4521a579bd25a92513d31b378b`。

- `local/evidence/gui05c-wave-track/input/` の独立したコピーを、日本語・1280 pt幅・Retinaで開いた。Wave Part 1を展開してChimeをクリックし、F11で専用窓を表示。［バリエーション］で2をオフからオンへ変更した。ネイティブの閉じるボタンでTimelineへ戻り、Undoで未保存マークが消え、Redoで戻ることを確認した。Command+Sで保存した。
- Wave Part 1の空レイヤーを選んでF11を押すと、両方式で［ウェーブトラックのプロパティ］となり、PChannel 1の入力欄が表示された。もう一度F11でTimelineへ戻った。AppKit側の実行ログに `Wave Properties window: AppKit` が記録された。
- `Layer Host.sgp` は入力 `0b8a28bbb10f068f291474a7e3b2ac7e7fef917436058450aa05e982136cbbbf`、保存後 `6dc77213eae7518aacb658bccef21bc51137e54aed23a0955bffc95cc5fdedf9` で、両方式の保存SGPは全バイト一致した。独立したRIFF検査でChimeのVariationマスク1→3、Pulseのマスク2と両項目のレイヤーの保持を確認した。WVPは入力のまま一致した。別起動後のメイン窓の `reopened.png` も一致し、AppKitの専用窓を開くとChimeのVariation 1・2がオンだった。
- 別起動したAppKit窓から通常再生し、内蔵48 kHzでWave 48,000 frames、ピーク0.20384346、自然終了を確認した。ストリーム欠落・期限超過・外部コールバック欠落は各0件。0〜6144 tickの範囲WAVは両方式で全バイト一致し、SHA-256は `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`。

専用窓の角のドラッグは未確認。AppKitでのアプリ内子文書の管理と、2文書の運用を含む統合比較は次の節目で扱う。
