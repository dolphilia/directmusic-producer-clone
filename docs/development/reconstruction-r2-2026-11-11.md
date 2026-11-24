# R2：Sequence編集と保存・演奏の接続

更新：2026-11-11。[全体計画](../plans/directmusic-producer-macos-reconstruction-plan.md)の継続記録。R0〜R1の記録は[前段の実装記録](reconstruction-progress-2026-11-10.md)。全計画は未完了。

## 実装

- New Project／New Filesで名前・種別・取消しを扱う。現時点の新規作成はSegment。後続の文書種別は無効にして理由を表示する。Modal終了後に窓が残る不具合を実機操作で見つけ、取消しと作成の両方で修正を確認した。
- Timelineを独立したeditorへ分離。Part・PChannel・snap、Tempo→Time Sig→Sequence→Bands、CC lane、拍子を反映する小節・拍・細かなgrid、再生cursor、水平scroll・鍵盤の1半音scrollを接続。
- 複数音符、範囲、選択、挿入・削除、drag移動・長さ、copy／paste／overwrite、Quantize to Snap、Velocity倍率を共通commandへ接続。各Partの選択・scroll・zoomは文書窓側に置く。
- Propertiesは選択に応じたページにし、Segment、Loop、Note、Tempo／Time Sig／Curve、Info、Track Groupsを編集できる。Enterで確定、Escapeで取消し。Enter後の入力focusが失われる問題を修正し、Spaceが文字入力へ届くことを確認。
- `logical time + signed offset = physical onset`を保つ一括編集を実装。Belongs to Beatの変更は発音位置を保ち、offset編集はlogical所有位置を保つ。並べ替え後の選択indexを返し、拡張record bytesを同じ音符へ保持する。
- CCカーブの読書きと図示、pitch bendの符号付き値、RPN／NRPNの2つの7bit parameter、shape、reset等を扱う。Clipboardは選択・範囲に含まれる元recordを保持し、未知subchunkはsource／destinationから勝手に複製・削除しない。
- 内蔵音源はCC7 volume、CC10 pan、CC11 expression、CC64 sustain、pitch bendの±2半音へ対応。PChannel 1と33等を同じMIDI channelに丸めず分離する。その他のcontrollerはデータを保持し、内蔵音源の対応範囲を画面で示す。
- 文書のrevisionとSegment投影をcacheし、描画のたびにRIFFを全parseしない。MeterMapは64bit整数で位置を往復し、境界を超す演算を拒否する。

## 根拠とMacで決めた規則

stripの種別順、1半音scroll、Belongs to Beatは参照基準B05のO。record配置・clipboard・curveはB06／B08のL、特に旧`sequence.cpp`・`document.cpp`を固定幅型と明示的なbyte処理へ抽出した。旧ソースをinclude・リンクしていない。

次はI（推定・Mac補完）である。

- 途中の拍子変更で前の小節を打ち切り、新しい小節を開始する。保存されたclockは動かさない。
- Tempo・Time Sigが複数ある場合は各trackを別行に表示し、保存順は変えない。演奏用のmapは従来の抽出規則に従い、最小の`trkh.position`を持つtrackから選ぶ。
- controller shapeはlinear／instant／4乗／逆4乗／cosineの近似。Resetはcurve終了位置＋Reset Durationで適用する。From Currentは保持し、現在は保存start値で近似する旨を表示する。
- panはequal power、pitch bendは既定±2半音。原版のDLS articulation・Composer・DMOと同じ音色・生成結果の証明ではない。
- Quantizeは選択したsnapへphysical onsetを丸め、offsetを保持する。copy/paste用clipboardは現在アプリ内で共有する。

## 確認した結果

Debug／ReleaseのCTestは各**23件成功・失敗0**。旧16件にcontroller rendering、metadataの読み込み検査、5つの編集検査を追加した。

| 追加検査 | 確認すること |
| --- | --- |
| document_text_validation | 不正な文書名・埋込Band名・Infoをadopt前に拒否し、現在文書・履歴と未知形式のopaque dataを保護 |
| signed_batch | 負のphysical onset、offset、Belongs to Beat、一括移動のindex、record拡張と拒否時の原状保持 |
| sequence_clipboard | range anchor、未知padding、note／curveの選択、overwrite、履歴 |
| controller_curves | 独立して確認するnative field位置、pitch bend bias、parameter、順序、offset |
| segment_settings | seghの既知fieldだけの変更、Info Unicode、無効loop、cacheのUndo／Redo、複数track |
| meter_map | 3/8等の変更境界、signed snap、INT64両端の位置往復、範囲外演算の拒否 |
| controller_render | sample位置でのCC7、channel分離、stereo pan、sustainとNote Off、pitch bend、ramp、reset |

実画面では次を確認した。

1. New FilesのCancelで窓が閉じ、文書が増えない。New Projectで`Sequence Work`、New Filesで`Melody`を作成。
2. 4音を入力し、最後の音符をduration 768へ変更。Belongs to Beatだけを変え、physical onsetを保ったoffset 768を確認。
3. 4音を次の範囲へcopy/pasteし、Undo／Redo後に8音を確認。37 clocksずらしてからQuantizeし、元の位置へ戻す。
4. CC7を127→0、duration 3072へ変更。Tempo 100、3/8・3 grids/beatを編集し、gridとPropertiesへ反映。
5. Play From Start、即時Stop、Project保存、終了、別プロセスでの再読込。
6. 再読込後にVelocity 96→80、Enter後のSpace入力、Escape、Undoを確認。context menuのVelocityで50%→48となり、Undoで96へ復元。
7. dragでduration 192→384、Undo、音高66→67・start変更を確認し、offset 768が保たれることを確認。Undoして保存checkpointへ戻し、正常終了。
8. 鍵盤Upの1操作でscroll値43→42、1半音だけ移動。

GUI保存物をproduction codecを使わないPythonの`struct`解析で検査した。length 6144、8音、offset 768が2音、Tempo 100、3/8・3 grids、CC7 127→0、JAZPから`Melody.sgp`への1参照を確認した。作業用Projectと解析JSONは`local/evidence/r2/SequenceWork.pro`、`Melody.sgp`、`gui-save-audit.json`。

再読込した編集済みProjectの最初のDebug版計測では、MacBook Proのスピーカー・44,100 HzのCore Audio callbackが243回／124,416 frames、最初の非ゼロ出力7,275 frames、再開後累計15,374 frames、peak 0.0720333、2回のStop後peakはいずれも0、device errorなし。`reopened-audio-debug.json`にscopeを含めて保存した。これはcallback上の出力であり、音響録音／system loopbackではない。

Release版の同じProjectでも、220 callbacks／112,640 frames、非ゼロ出力7,275→14,550 frames、2回のStop後peak 0、errorなしを確認した。左右両出力を計測するようにし、同じ作業SegmentのCCを独立したbyte操作でCC10・127・Instantへ置換した`PanRight.sgp`でもprobeが成功した。右だけの出力を無音と誤判定しない。生成条件と結果は`pan-right-debug.json`に対応する。

metadata検査では、使用するroot名・Info・埋込Band名を読み込み時に検証する。旧入力の埋込AudioPath名には終端後の値があるため、Segment段階ではその未編集データをopaqueに保持する。未使用のmetadataまで強制解釈して旧入力を拒否しないことも回帰検査に含めた。AudioPathの意味の検証はR6で行う。

## 継続する作業

この記録以降のprimary・loop・境界・再生中更新は[R3記録](reconstruction-r3-2026-11-11.md)へ進んだ。以下のR3記述はR2時点の残件であり、現在の実装状態はR3記録を参照する。

この記録で残した複数track追加、rubber-band／range、Info・loop・group、zoomと小さい内部窓の検証は[TimelineのRelease回帰記録](reconstruction-r2-timeline-regression-2026-11-11.md)へ進んだ。

R3ではprimaryとactive窓の独立、loop・boundary・metronome、MIDI／SMF、再生中のplan更新へ進む。現在の文書編集はcallbackを外してplanを更新するため、再生を止める。cursorから開始するときの、すでに鳴っている長い音符のchaseも未実装。Loop設定は保存できるがruntime loopは未接続であり、画面にも表示する。

Band／DLS／Wave、Style／和声、AudioPath／Script等はR4〜R6、統合・負荷・配布はR7の対象で、未完了。R0の物理音・録音照合も未完了として維持する。
