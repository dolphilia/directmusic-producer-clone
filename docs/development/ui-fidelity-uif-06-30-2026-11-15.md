# UIF-06-30 リンク中のPattern PartでCC要約を展開する

## 原版の図と試験入力

O。図01・02を個別に目視した。図01には、PChannel 11の2表示のうち下のL11、空の12、L13、L11とL13の `AT(M), ModWh` がある。図02ではL13の要約が `CC: Mono AT`、`CC: 1 Mod Wh` の順に各82 pxの行へ開き、右端に各行を閉じる四角がある。L11は要約のまま。縦スクロールすると、第5〜6小節にあるMod Wheelの青い段と第3小節の空白が見える。本文と2図のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#l13-から-mod-wheel-曲線を追加) · [図01](../../legacy/windows/docs/analysis/original-gui/figures/patcc-01-linked-open.jpg) · [図02](../../legacy/windows/docs/analysis/original-gui/figures/patcc-02-l13-cc-lanes.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-30/reference.sha256)

D。原版の作業記録は凍結入力28件を指す。参照先のWindows作業ディレクトリは現行チェックアウトに含まれていない。今回の入力はUIF-06-21のFarmGameProject 22ファイルの複製とし、SSBirdの `pprc` の開閉値3バイトを図01に合わせた。L11の2表示とL13を展開し、空の12を折りたたんだ。L13のVariationマスク1、L11の両表示のマスク3、L11とL13が共有するGUIDと `ppfd=1`、27ノート、230曲線を保持した。Variation 1で見えるMod Wheelは3,180〜3,960 tickの61件。Mono ATの45件はVariation 2に属する。[リンク済みの保存元](ui-fidelity-uif-06-21-2026-11-15.md) · [RIFF照合](../../local/evidence/ui-fidelity/UIF-06-30/verification.json)

## macOS Release版の照合

L。変更前の要約には無効な四角があった。変更後は右端のボタンで対象表示のCCだけを開き、原版と同じ順序・高さで既存の曲線を表示する。第3小節とMono ATは空白で、Mod Wheelは第5〜6小節に青い横縞と暗い先端で描画され、6小節の右は白地になる。縦位置を1280 ptで178→333 pt、900 ptで275→431 ptへ送ると下段まで届いた。L11の2表示はいずれも要約を保持した。[変更前](../../local/evidence/ui-fidelity/UIF-06-30/baseline-l13.jpg) · [1280 ptの要約](../../local/evidence/ui-fidelity/UIF-06-30/wide-final-summary.jpg) · [1280 ptの展開](../../local/evidence/ui-fidelity/UIF-06-30/wide-final-open.jpg) · [900 ptの展開](../../local/evidence/ui-fidelity/UIF-06-30/narrow-final-open.jpg) · [既存曲線の描画](../../apps/desktop/src/editors/Timeline.cpp#L4095)

L。1280 ptでは下段の四角、900 ptではSpaceでL13を要約に戻した。両幅で要約ボタンのフォーカス枠を表示し、続けてSpaceで展開・折りたたみできた。Computer UseのAX出力は折りたたみ直後のフォーカスを `File` と報告した。キーボード応答と画面上の枠を確認し、支援技術の読み上げは未照合とした。1280 ptの試行でUndo／Redoを確認した。[下段からの折りたたみ](../../local/evidence/ui-fidelity/UIF-06-30/wide-final-refolded.jpg) · [900 ptの再展開](../../local/evidence/ui-fidelity/UIF-06-30/narrow-final-key-reopened.jpg) · [操作時のAX記録](../../local/evidence/ui-fidelity/UIF-06-30/accessibility.json)

D・L。Windows SDKの `DMUS_IO_STYLECURVE` に基づいて既存の曲線を読み、表示中のVariationで絞った。取得済みの原版DLLでは `cvau` を表示単位で読み、モード1で要約を作り、モード0で各コントローラーを開く経路を確認した。Mac版も対象 `pprl` 内に4バイトの `cvau` を保存する。展開・要約の各SGPの差はL13の12バイトのチャンクと親の長さ欄だけ。両幅でそれぞれ別プロセスから復元し、元のノートと曲線、PartRef、L11の表示、他20ファイルを全バイト保持した。PROの差はSSBirdの更新情報。[原版DLLの抽出記録](ui-fidelity-uif-06-15-2026-11-15.md) · [DLLの表示モード処理](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt) · [保存処理](../../modules/formats/src/style.cpp#L412) · [展開の復元](../../local/evidence/ui-fidelity/UIF-06-30/wide-reopened-expanded.jpg) · [要約の復元](../../local/evidence/ui-fidelity/UIF-06-30/narrow-reopened-folded.jpg) · [バイト照合](../../local/evidence/ui-fidelity/UIF-06-30/verification.json)

L。GUI待機中の48 kHz Core Audio callbackを確認した。0〜4,608 tickを48 kHzで書き出したステレオWAVは、要約版と展開版ともにUIF-06-21の172,800フレームのWAVと全バイト一致した。曲線の読み取り、表示単位の保存、Undo／Redoと再生リビジョンを既存テストに追加し、Release CTestは145件成功した。[Release CTest](../../local/evidence/ui-fidelity/UIF-06-30/ctest-final.log)

## 受入と残項目

図01・02で確認できるL13の独立した展開・順序・既存曲線・スクロール・再折りたたみを受入。原版の凍結入力を使った比較、原版による保存ファイルの再読込、支援技術の読み上げ、実音の聴取は未確認。青い短い曲線の横縞は図に基づく近似。次は図03〜06のDraw Curveと曲線のプロパティを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
