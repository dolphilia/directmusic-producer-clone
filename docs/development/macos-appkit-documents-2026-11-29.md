# AppKitワークスペースの子文書

`PRODUCER_APPKIT_WINDOWS=1` で、メイン窓の作業領域をAppKitのクリップ付きビューとして設け、子文書をそれぞれのサブビューに載せる。サブビューの表示・前後関係とクリップはAppKitが管理する。C++のWorkspaceは従来の整列、最小化欄、アクティブ文書、保存確認と履歴を管理する。クラシックな子窓枠、編集コントロール、Reskia描画をサブビューから使用する。[Workspace](../../apps/desktop/src/appearance/Workspace.cpp) · [AppKitのビュー](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm)

試作ではタイトルをクリックしても、再生対象が前の文書に残るケースがあった。AppKitのマウスイベントでクリック先のサブビューを判定してアクティブ文書へ反映し、閉鎖取消し時に文書へフォーカスを戻すよう修正した。最大化時に描かれていた1 pxの縁も現行の描画条件に揃えた。

## 候補と入力

通常構成とReskia試作構成をarm64 Releaseでビルドし、CTestは各159/159。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/appkit-documents/`。使用候補の実行ファイルSHA-256は `08f99aa05a51244eba0729f50c589cd8654def82a3dcb8adf758fbe17a33baef`。`events-appkit/` と `events-juce/` で、同一バンドル、900 pt幅、Retina、日本語の条件を使った。入力の `Windows Focus Baseline.pro` は `f97f8d7af52316d736175f1277e51f784968e742094c9bd7af1314e76bc56e31`。`EditPosition.sgp` は `88c17a7f44a926b098a110596d09c73c1ad4068763ae8c34f8d71eef35868cbe`、`Velocity.sgp` は `a432e68cc3e9a41c287536b86436d1c490a551f34d8c9ccfd7df8478a79e7b6f`。全8ファイルを第2段階の比較用Projectから独立して複製した。初期のReskia Sequenceとクラシック共通部品を含む `start.png` は全バイト一致した。

## 実機のウィンドウと編集

- Velocityの表示中に、同じProjectのEditPositionを［開く］から加えた。［上下に並べる］で2文書が同じウィンドウに表示され、両方式でアクティブ文書の青いタイトル帯と背面文書の灰色のタイトル帯を確認した。AppKit側はVelocityのタイトルをクリックすると、メイン窓のタイトルとTransport対象がVelocityへ変わった。EditPositionのピアノロールをクリックすると、どちらもEditPositionへ変わった。JUCE側の前面切替は［ウィンドウ］メニューで照合した。
- Velocityを最小化すると、タイトルとTransport対象がEditPositionへ切り替わり、最小化欄からVelocityを復元すると、どちらもVelocityに戻った。
- EditPositionに対してCommand+A／Xを使い、子窓の閉じるボタンで保存確認を出した。［Cancel］は変更済みマークと編集対象を保持し、Command+Zで変更を取り消せた。もう一度同じ編集をして［Discard］を選ぶと、両方式ともVelocityに戻り、Project一式のSHA-256は入力と一致した。
- EditPositionを開き直し、同じ編集から［Save］で閉じた。Velocityの編集窓と元のSGPを保持した。両方式の保存済み `EditPosition.sgp` は全バイト一致し、SHA-256は `2f0937e9e4d6f6d4264bf36f45c96de3b845e35a0fe873d6973d91ac390a3351`。RIFF検査で変更はSequenceの `seqt` に限られ、64→24 bytesになった。Projectの差はEditPositionの `filh` にあるファイル更新時刻で、両側とも実際の時刻と一致した。
- 保存済みのEditPositionを別プロセスで開き直した。Reskia Sequenceを使った `reopened.png` のSHA-256は両方式で `f7b36466e3695911f14a5d9b0f3e659100029ea67fe905007be1020caf878a59`。AppKit側は `reopened.log` に子文書のホストとSequenceのReskia実行を記録した。

## 音声と残件

両方式で、残ったVelocityを通常のツールバーから再生・停止した。内蔵出力48 kHz、非ゼロのフレームは346,808、ピーク0.03793909、期限超過と外部コールバック欠落は各0件。停止までの時間は手動操作のため異なる。別起動で0〜12,288 tickを書き出した8秒のWAVは全バイト一致し、SHA-256は `64be34cfa63cc94588dc840f474ece69c66dc54dec33a6f1fc8c81670d9243e6`。

## Project Treeからのドロップ回帰

子文書をAppKitのサブビューに移した直後は、同じ操作でJUCE側にだけWave項目が配置された。ルートのJUCEビューが受け取った内部ドラッグは、AppKitの作業領域で手前の文書を選び、その編集コントロールへ渡すよう修正した。修正候補のSHA-256は `e8e674aa57b19de44bd6112d13d8822d5fffb7f61c442c7aaa1047f8052601cf`。通常構成とReskia試作構成のarm64 Releaseを再構築し、CTestは各159/159。

`local/evidence/gui05c-wave-track/input/` のコピーを、日本語・1280 pt幅・Retinaで開いた。Wave Part 1を展開し、2倍画像の `(168,270)` にあるChime.wvpから `(599,430)` の空レイヤーへドラッグした。修正後のAppKit側は変更、Undo、Redo、保存を確認し、JUCE側と同じ `Layer Host.sgp` を生成した。SHA-256は `50c18e111a676aad1639a81ea8f5c090c01f264b993dd43c7553563cde114e9b`。独立したRIFF検査で、追加されたChimeはレイヤーa・0.500秒・Variationマスク3。元の2項目とWVPは保持した。証拠は `wave-drop-fixed/` と `wave-drop-juce/`。ドラッグを保持した状態でのガイド描画は未確認。

## 配布候補の展開試験

ドロップ修正後の候補を `distribution-smoke/` に複製し、同梱の `libreskia.dylib` とアプリバンドルをアドホック署名した。ZIPのSHA-256は `17346016a9ec6640f2c2b47231bb0d2d15bf2c9154883c8388a3c7374d3f0d16`。展開先で `codesign --verify --strict --deep` が成功した。展開した候補を両方式で起動し、追加したWave項目を含むProjectを読み込み、起動時の内容画像は全バイト一致した。実行ファイル・dylibのハッシュとリンク先は `release.sha256` と `*-dependencies.txt` に記録した。

AppKitの複数ディスプレイでの位置復元、子窓のドラッグ・境界リサイズ、全画面とメイン窓の最小化の往復、他の編集画面を含む統合回帰を追試する。配布版の切替判定は統合候補の結果を使う。
