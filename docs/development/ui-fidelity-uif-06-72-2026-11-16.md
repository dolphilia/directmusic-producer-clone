# UIF-06-72 Chord Inversionの4段、Next、Legal?

## 原版の資料と比較入力

O。図41ではChord Inversionの4段に左の元の鍵盤、Next、右の候補鍵盤、チェック済みのLegal?と緑の試聴ボタンが並ぶ。図42は第4段のNextを1回押して、右の最低音を1オクターブ上へ移した状態。図43ではその候補の鍵盤を表示したまま、第4段のLegal?だけがオフになる。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#chordscale-と-chord-inversion) · [図41](../../legacy/windows/docs/analysis/original-gui/figures/harm-41-chord-inversion.jpg) · [図42](../../legacy/windows/docs/analysis/original-gui/figures/harm-42-next-inversion.jpg) · [図43](../../legacy/windows/docs/analysis/original-gui/figures/harm-43-inversion-legal-off.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-72/reference.sha256)

D・I。同梱Helpでは各段の候補を巡回し、ルート位置は常に許可、初期状態は全候補を許可する。SDKでは `dwInversionPoints` が転回可能な音程のビットを持つ。原版の観測値 `0x00ff0ff0` と第4段のパターン `0x99` から、第1転回は根音から3半音目までに対応するビット0〜3と12〜15を落とすと推定した。1オクターブに収まる和音では候補を隣の構成音で区切り、許可範囲を第2オクターブにも適用する方式を採用した。オクターブをまたぐ和音では24ビットの範囲で区切る。原版の生SGPや他の和音で全候補のビット対応を照合できていない。[同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/chordinversiontab.htm) · [Microsoft SDKのDMUS_IO_SUBCHORD](https://learn.microsoft.com/en-us/previous-versions/ms808205%28v%3Dmsdn.10%29) · [原版の保存結果](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#別起動と保存値)

L。UIF-06-71で保存した合成Project2を複製した。初期状態の比較では元の4段のゼロマスクを、同梱Helpの全許可に合わせて比較用コピーだけ `0x00ffffff` にした。元のファイルも複製して確認し、既存のゼロマスクではルート位置がオン、第1転回はオフと表示され、別途開いて終了しても全ファイルが一致した。今後のGUIの新規Chordは全許可から始まる。macOS 15.6.1のReleaseで1280／900 pt、停止中のSegment1、第2小節第2拍を使った。[前ケースの保存値](ui-fidelity-uif-06-71-2026-11-16.md#保存別起動と判定) · [比較入力の調整](../../local/evidence/ui-fidelity/UIF-06-72/prepare.py) · [既存のゼロマスク](../../local/evidence/ui-fidelity/UIF-06-72/legacy-zero-next.jpg)

## 4段の表示・編集・試聴

L。段の選択と16進数欄で行っていた編集に、4段の読み取り専用鍵盤、Next、Legal?、試聴を追加した。旧16進数欄はChord/Scaleの詳細欄へ移した。両幅でFlatsに切り替え、Chord Inversionの `2Db`・`M`、4段の鍵盤とルート位置のチェックを確認した。第4段のNextを1回押すと、右鍵盤がD♭2・E2・F2・A♭2からE2・F2・A♭2・D♭3に変わり、左鍵盤と他の段はそのまま。EditのUndoは無効だった。Legal?をオフにすると表示中の候補を保ったまま第4段のチェックだけが消えた。[修正前](../../local/evidence/ui-fidelity/UIF-06-72/baseline-inversion.jpg) · [4段の初期表示](../../local/evidence/ui-fidelity/UIF-06-72/wide-initial.jpg) · [Next](../../local/evidence/ui-fidelity/UIF-06-72/narrow-next.jpg) · [Legal?オフ](../../local/evidence/ui-fidelity/UIF-06-72/narrow-legal-off.jpg) · [パネルの実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2121)

L。緑のボタンは、表示中の候補を同じSegmentの時点とグループで、既存の鍵盤試聴経路とPChannel 1を使って鳴らす。両幅でLegal?オフの候補を押し、停止中のCore Audio callbackで48 kHz、ピーク4声、非ゼロ12,718フレームを確認した。この結果はcallback上の試聴で、原版との音色比較や実音の録音・聴取は保留。[試聴の接続](../../apps/desktop/src/Main.cpp#L1391) · [音声とデータの照合](../../local/evidence/ui-fidelity/UIF-06-72/verification.json)

## 保存、別起動と判定

L。独立したRIFF読取で、一致したのはグループ1の3840 tickのChord 1件。比較入力からのSGPの差は第4段の `0x00ffffff` → `0x00ff0ff0` の2バイトだけで、音高・パターン、他の3段、他の8トラック、Segment2.sgpを保持した。Project2.proはSegment1参照の更新時刻が変わり、サイズは同じだった。両幅の最終SGPは全バイト一致。別起動ではルート位置から始まり、Nextを1回押すと右鍵盤とLegal?オフが戻った。再読込後に3ファイルの内容と更新時刻は同一で、Release CTestは145件すべて成功した。[別起動後の900 pt](../../local/evidence/ui-fidelity/UIF-06-72/narrow-reopened-next.jpg) · [RIFFと別起動の照合](../../local/evidence/ui-fidelity/UIF-06-72/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-72/ctest-release.log)

図41〜43を目視し、累計10／22。4段の表示、Next、対象のLegal?切替、保存・別起動は修正して受入。この許可マスクを用いた通常演奏での転回制御、他の和音のビット対応、原版の生SGPとの直接比較、ネイティブのタイトルバーやフォーカス表現の差は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
