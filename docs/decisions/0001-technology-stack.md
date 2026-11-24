# 0001：C++20＋JUCE 9＋CMakeを採用する

状態：採用済み。決定日：2026-11-10、ユーザー指定。

## 判断

新しい製品はC++20、JUCE 9、CMakeを軸にし、macOSではCore Audio／Core MIDIを利用する。GUI、デバイス、音声処理の基盤にJUCEを使い、音楽モデルと編集規則はアプリ側で所有する。

既存C++の知見を活かす。追加指示による[採用判断0003](0003-producer-reconstruction-first.md)に従い、まず原版に近いMac版を再構築し、その後にブラッシュアップする。旧COM構成・32bit ABIを内部へ持ち込む必要はない。

## 適用範囲

基本案はJUCE単体の基盤。Tracktion Engine等は調査時の比較資料として残し、導入の必須工程にはしない。必要性が生じた場合は別の採用判断として記録する。

JUCEのcommit固定、公開・配布時のライセンス方式、依存物のnoticeは実際の導入時に扱う。この採用記録は、既存コードのライセンス変更や商用契約の締結を意味しない。

詳細な比較と出典は[技術スタック調査](../reference/macos-technology-strategy-2026-11-10.md)。現在の実施順序と受入条件は[Mac先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)に定める。
