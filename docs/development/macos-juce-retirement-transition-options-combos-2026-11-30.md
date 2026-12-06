# Transition Optionsの境界・Segment・Patternコンボ

2026-11-30。Performance Boundary、Transition Segment、Transition Patternの閉じた欄を固定Reskiaの専用NSView、候補をAppKitのNSPanelへ接続した。選択ID、Alignに伴う関連部品の無効化、親のOK／Cancelは既存のTransition設定へ渡す。Transportボタンの右クリックから開く `Transition Options` が対象。親ダイアログの枠と他の部品、通常のTransition実行はそれぞれの台帳行で追跡する。[ダイアログの入口](../../apps/desktop/src/appearance/TransportOptions.cpp) · [旧欄と一覧の採取](macos-juce-retirement-dls-target-combo-2026-11-30.md#transition-optionsの再開用比較)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄・一覧の展開実行ファイル | `ede696e5d2b3999bfd56d34416327f8db97324700ea9a7c581b5554053eac3c7` |
| 専用欄・一覧の展開実行ファイル | `70989b685ccdf590ac4a42011b64a2a48223b02dc2983a67ce6d212e8ca3cf59` |
| 同候補のアドホック署名ZIP | `a93a81f666732d6c73135be6c80476126bfcd5c7bcad822aea33aedfb6627101` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Count Study.pro` | `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440` |

標準Releaseで全160 CTest、Reskiaなしの比較構成で全159 CTestが成功した。空の場所への展開と、`codesign --verify --deep --strict`、arm64を確認した。両候補で別作業コピーを `--open`、`--ui-settings`、`--monitor-probe` で起動し、AppKit窓・外枠と固定Reskiaを有効にした。音声機器の照会が応答しないため、画面の試行には機器列挙を省く同じ診断設定を用いた。各試行のハッシュは `input.sha256` と `settings.sha256` にある。

## 通常操作と表示

1. TransportのTransitionボタンを右クリックし、`Use Segment's Default` を外す。既定状態ではPerformance Boundaryの欄が無効で、チェックを外すとBarlineの欄が有効になる。開いた一覧をEscで閉じると親のモーダル状態とBarlineが維持され、フォーカスは欄へ戻る。
2. Performance BoundaryのAlign to Beatを候補行の右端から確定し、Transition SegmentとTransition Patternが無効になることを確認した。Beatに戻して `Six Eight.sgp: Six Eight` を右端から選んだ。Transition Patternの `None` を開き、Escで欄へ戻った。両候補とも親をOKで閉じて再表示するとBeatと選んだSegmentが復元された。Projectと参照ファイルは試行前後で全バイト一致した。ダイアログの保持は同じプロセスで照合した。
3. 英語1280 ptと日本語900 ptの1×／2×で同じ操作を行った。英語2×の欄はPerformance Boundaryが178×18 pt、残り2欄が189×19 pt。候補の行高は11 ptで一致し、新候補の一覧は順に178×101、189×24、189×13 pt。両候補とも各欄の直下に表示し、右端のクリックで確定できた。旧候補のAX行から求めた比較領域は新候補の一覧窓より左右各1 pt広いので、左右位置を揃えて画素を比較した。Barlineの濃い字形幅は58物理px、小節線は52物理pxで一致した。英語の有効欄は356／12,816、境界一覧は7,770／71,912画素、日本語は578／12,816、10,000／71,912画素が変化した。配置と文字輪郭を分けた計測は `transition-combo-pixels.txt` にある。

## 復旧と引継ぎ

`PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で初回のサーフェス作成失敗を起こした。AppKitの `Choices unavailable` と再描画後の一覧を撮影し、復旧後の親のOKと再表示まで照合した。別起動ではPerformance Boundaryの一覧を開いたまま、同じ画面で2×→1×→2×と切り替えた。初回の切替では欄と一覧、二度目では開き直した一覧が前のReskiaフレームを保持した。復旧後にAlign to BeatとBeatを確定し、親の欄とフォーカスを確認した。試験後は2×に戻した。旧候補には `Combo popup items`、新候補にはこの3項目の `Classic combo menu: dedicated Reskia NSView in AppKit panel` が記録された。直前に移したDLS Conditionsの選択・取消し・AXも再試験した。

このダイアログはAppKitの独立窓として画面PNGを採取した。主窓の診断PNGに加え、独立ダイアログや短命なビューを採取する経路は外枠の段階で照合する。設定を使った実機再生と物理ディスプレイ間の移動を引き継ぐ。外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `transition-combos-baseline/`、`transition-compare-*`、`transition-checked-*`、`transition-one-x-*`、`transition-scale-failure-final/`。ビルドと署名は `transition-options-combos-native/` にある。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## Metronomeの再開用比較

候補 `70989b68…` の `Count Study.pro` でMetronomeボタンを右クリックした。英語1280 pt・2×でBeat One Note valueの `C 3 - Kick Drum 1` とOther Beats Note valueの `C# 3 - Side Stick` が一覧の先頭に出る。欄は両方173×18 pt、一覧は173×86 pt。スクロールで別の行を表示し、下矢印とEscでそれぞれ元の値とAXフォーカスに戻った。親のCancel後もProjectと参照素材は全バイト一致した。`metronome-notes-baseline-checked/` に2種類の欄、初期一覧・スクロール後の画像とAXを保存した。再現スクリプトは `metronome-note-baseline.zsh`。先行の専用行は一覧窓とスクロールバーにJUCEを使っているため、既定の共用NSPanelに接続する際は選択行を先頭に出す配置も引き継ぐ。[先行の長い一覧](macos-juce-retirement-common-controls-2026-11-30.md#metronomeの独立した候補一覧)
