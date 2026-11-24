# UIF-06-44 同音高で重なるPattern音符の表示

## 原版の図と入力

O。照合済みの図01・02を再確認した。図01は13のVariation 2だけが有効で、中央の長い音符は青い。図02では1と2が有効になり、同じ位置の音符は重なる部分が紫の斜線、右端の単独部分が青い。図から斜線は右下がりで約8 px間隔と読める。本文と両図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の重なりを選択したときの配色と、元SGPの実物は未取得。[図01](../../legacy/windows/docs/analysis/original-gui/figures/varplay-01-open.jpg) · [図02](../../legacy/windows/docs/analysis/original-gui/figures/varplay-02-both-visible.jpg) · [原版の重なり拡大](../../local/evidence/ui-fidelity/UIF-06-42/original-02-both-visible-overlap.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-44/reference.sha256)

D。UIF-06-42のResetオフ・両方表示版を複製した。13の同じMusic Value `0x8000` には、384 tick・長さ208のVariation 1と、1,920 tickから始まる長さ1,088のVariation 1および長さ1,020のVariation 2がある。後者2音の共通区間は1,920〜2,940 tick、1だけの末尾は2,940〜3,008 tick。修正前の両幅では全区間が青かった。[入力の来歴](ui-fidelity-uif-06-42-2026-11-15.md) · [修正前の拡大](../../local/evidence/ui-fidelity/UIF-06-42/wide-both-overlap.png) · [音符レコードの照合](../../local/evidence/ui-fidelity/UIF-06-44/verification.json)

## 実装とmacOS Release版での照合

D・I。Segmentに組み込まれたPatternピアノロールで、表示中の音符の開始・終端を音高ごとに並べ、2音以上ある区間だけに紫と淡い紫の斜線を描いた。短い音符を操作しやすくするために表示幅を広げても、重なりの判定には保存された長さを使う。ドラッグ中はプレビュー中の音高と長さを使う。選択中は既存の選択色を最前面に描く方式とした。[描画の実装](../../apps/desktop/src/editors/PatternRoll.cpp#L275)

L。1280／900 ptで1と2の両方を表示すると、13の重なる部分が斜線になり、末尾と第1小節の離れた同音高の音符は青かった。1だけ、2だけでは斜線が消え、それぞれの長さで青く表示された。重なりをクリックすると選択音が赤く、空白をクリックすると斜線が戻った。離れた音符を選ぶとその音符だけが選択色になり、長い音符の斜線は保持された。1280 ptの別起動で、両方の表示と斜線を再確認した。[1280 ptの両表示](../../local/evidence/ui-fidelity/UIF-06-44/wide-both-piano-roll.png) · [900 ptの両表示](../../local/evidence/ui-fidelity/UIF-06-44/narrow-both-piano-roll.png) · [1だけ](../../local/evidence/ui-fidelity/UIF-06-44/narrow-solo1-piano-roll.png) · [2だけ](../../local/evidence/ui-fidelity/UIF-06-44/narrow-solo2-piano-roll.png) · [重なりの選択中](../../local/evidence/ui-fidelity/UIF-06-44/narrow-overlap-picked-piano-roll.png) · [選択解除](../../local/evidence/ui-fidelity/UIF-06-44/narrow-overlap-unpicked-piano-roll.png) · [別起動](../../local/evidence/ui-fidelity/UIF-06-44/wide-reopened-both-pt.jpg)

D・L。表示を元に戻してSave Projectを実行し、両幅ともSGP、PRO、他20文書のSHA-256が入力と一致した。両表示の2本と900 ptで収録した単独2のSMFは、それぞれ変更前のUIF-06-43の対照と全バイト一致した。収録は自然終了3.600秒・4,608 tickで、両幅のモニターに48 kHzのCore Audio callback、DLS発音フレーム、収録ドロップ0を確認した。実音の録音・聴取と物理MIDIは未実施。ReleaseビルドとCTest 145件が成功した。[1280 ptのSMF](../../local/evidence/ui-fidelity/UIF-06-44/wide-both-play.mid) · [900 ptのSMF](../../local/evidence/ui-fidelity/UIF-06-44/narrow-both-play.mid) · [900 ptの単独2のSMF](../../local/evidence/ui-fidelity/UIF-06-44/narrow-solo2-play.mid) · [画像・保存・MIDIの独立照合](../../local/evidence/ui-fidelity/UIF-06-44/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-06-44/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-44/ctest-release.log)

## 判定

同音高の重なり、単独部分、Variationの切替、選択と解除、保存と演奏を照合し、UIF-06-42で保留した斜線を修正して受入。今回の図は再確認のため、資料の目視は引き続き8／29点。次はUIF-06-45で単独試聴から両表示へ戻すときの再生選択を、Resetとループ折返しを含めて照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
