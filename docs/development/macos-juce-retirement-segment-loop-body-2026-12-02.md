# Segment Propertiesのループ本文の描画退役

2026-12-02（日本時間）、段階2。「ループ」のClock TimeとMusic Timeの時刻ラベル、小節・拍・グリッド・ティックの見出し、Resetボタン、本文内エラーを、既存のLoop用Reskia面からAppKitへ提示する。Resetは高さ16 ptに合わせて文字の上下余白を設定した。クリック、キー入力、AXと編集コマンドは既存ホストが仲介する。比較構成では従来のラベルとボタンを描く。[Loop本文の実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用ボタン描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp)

## 候補と素材

先行候補はInfoフォーム移行後の `db1954b6…`。同じProjectの独立コピーを使用し、環境変数による描画や窓の切替を指定せず浮動Propertiesを開いた。標準ReleaseのCTest 160件と比較構成159件が通過した。`ClassicButtonPaint.cpp` と `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/segment-loop-body-final.LJn5Ft/sha256) · [標準CTest](../../local/juce-retirement-dec01/segment-loop-body-final.LJn5Ft/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/segment-loop-body-final.LJn5Ft/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `55fc43325343b0d4bce1ff61e5ba019bd30dc527bc05c8a5b7dc58352182c1ef` |
| アドホック署名済みZIP | `13b4063b26edaec807a5a37e9ef7fd54e757e1a017f244cd50e0f64d4292b838` |
| 入力 `Transport.pro` | `4414d71e7550c167691c94bc4f043910330fba1773bdfa7a3a95f1fe3d4cfbfd` |
| 入力 `Transport Proof.sgp` | `ed44bcbf652c67bbc70e2291262071edadd06b65e1ae4c1c5413a70a6908ef86` |

## 時間方式の操作と保存

`Transport.pro` の `Transport Proof.sgp` でF11から「ループ」を開いた。Infiniteを解除し、Repeatへ2を入力して上スピンで3にした。RepeatからInfinite、Clock Time、Start、EndへのTabと逆方向を確認した。Music Timeの開始を2小節目へ変更し、Undo／Redoと拍のEscを照合した。Clock Timeに戻して `3000.125` msと `5000.5` msを確定した。Endに負数を入力すると既存の警告が開き、OKでEndに戻ってEscで `5000.5` msを復元した。日英の保存SGPは先行と全バイト一致し、別起動でRepeat 3、両端点を確認した。SHA-256は `1d5a592eee79c8999d42cd0009564fbec2d71e7fb6ff7bd12abfc4876e8c8dc8`。[再現手順](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/edit.zsh) · [英語の操作・別起動](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/candidate-final-en/) · [日本語の操作・別起動](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/candidate-final-ja/)

## Resetと本文エラー

上記の編集済みSGPを複製した。Repeatが0のときResetが無効になり、Undoで再び操作できた。ボタンの押下と解放後のフォーカス、Undoで入力SGPに戻ること、RedoでReset後のSGPに戻ることを照合した。Reset後はMusic Timeの実効範囲が0〜48,384 tick、Clock Timeの端点は `3000.125` msと `5000.5` msだった。Reset後の保存SGPは先行と全バイト一致し、SHA-256は `9abbb5d8895df537d2a7d968cc4039502e36913c255aa7e0f4ede0e3e4799852`。[先行の操作](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/baseline-restored-en/reset-scroll/) · [候補の操作](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/candidate-final-reset-en/reset-scroll/)

ウィンドウを446×228 ptへ広げ、最小の391×200 ptへ戻した。Clock Time Endへ `5000.00001` msを入力し、本文の赤いエラーを確認した。38 pt下へスクロールすると警告全体が表示され、上のグループと入力欄はタブより下でクリップされた。上へ戻りEscで `5000.5` msを復元し、編集済み素材のバイトを保持した。Resetの無効・押下・フォーカスと本文エラーのAX矩形は先行と一致した。[操作手順](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/remaining.zsh) · [スクロール後の画素差](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-geometry-error-bottom.log)

## 表示と復旧

日英1×／2×で時刻ラベル、見出し、Resetの9領域は先行とAX矩形が一致した。1×の8,778画素中、英語1,594と日本語1,768、2×の35,112画素中、英語4,874と日本語4,919に字形とベベルの差があった。日本語Resetの文字幅を調整し、先行と同じ122／246 px、英語は同じ132／265 pxになった。`--snapshot-properties` で日英の診断PNGを採取した。[英語1×](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-geometry-en-1x.log) · [英語2×](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-geometry-en-2x.log) · [日本語1×](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-geometry-ja-1x.log) · [日本語2×](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-geometry-ja-2x.log)

`PRODUCER_SEQUENCE_SURFACE_FAILURE=initial` の初回作成失敗でAppKitの状態表示に進み、`resize` で倍率を2×→1×→2×に往復すると作成失敗時に直前のReskiaフレームを保持した。両方の復旧後にRepeat 4を入力・保存した。複数行描画を共用するInfoで破損Versionの警告と読み取り専用欄を再試験し、保存後も破損素材のバイトが一致した。[初回失敗](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-failure-initial-en/initial-failure/) · [倍率変更時の失敗](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-failure-resize-en/resize-failure/) · [Infoの回帰](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/info-regression/malformed-version/)

独立したRIFF検査で通常編集とResetの変更が `segh` に限られることを確認した。通常編集のMusic Time終端は、Segment末尾を示す保存値0。Reset後は48,384 tickを明示する。再生開始は3,072 tickで、Clock Timeの保存値は30,001,250と50,005,000（100 ns単位）だった。[独立RIFF検査](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-riff.log)

## 音声の照合

先行と最終候補で保存Projectを起動した。Play From Startで3回折り返し、Elapsed 11.001625秒、Offset 5.0005秒で自然終了した。再演奏中にStop Immediatelyを押して停止した。48 kHzのCore Audio callbackで両候補の発音、自然終了後と手動停止後の無音を確認した。0〜3,072 tickの範囲WAVは96,000フレームで全バイト一致し、SHA-256は `2d1b9b198474c7726123e64a9e474f9edeffc2e86459639cf46cd5811a12e413`。音響録音と聴取は統合試験へ引き継ぐ。[再現手順](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/audio.zsh) · [再生とWAVの独立検査](../../local/juce-retirement-dec01/segment-loop-body-proof.h8OSM6/final-audio.json)

CT2000X8に署名済み候補、入力素材、保存結果と検証資料を保管した。コピー先の署名、保存SGP、範囲WAVと全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-segment-loop-body-2026-12-02.tsv)
