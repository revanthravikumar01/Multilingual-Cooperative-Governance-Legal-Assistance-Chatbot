import 'package:audioplayers/audioplayers.dart';

import 'civi_audio.dart';

/// Short fixed spoken prompts (language names, accessibility instructions), bundled with the app
/// in assets/audio/prompts/ so they play instantly. They were recorded with the local speech
/// service by backend/app/scripts/make_prompts.py; run it again after changing a prompt's text.
///
/// Played only when the app is the speaker (CIVI_APP_SPEAKER). A new prompt cuts off the previous
/// one, so pressing Language quickly only says the language that ends up highlighted.
class CiviPrompts {
  CiviPrompts._();
  static final CiviPrompts instance = CiviPrompts._();

  final AudioPlayer _player = AudioPlayer();

  /// Plays `assets/audio/prompts/<name>.wav`. Waits until it has finished playing (or was cut off).
  /// Never throws: a prompt that can't play (e.g. the browser hasn't been clicked yet) is skipped.
  Future<void> play(String name) async {
    if (!CiviAudio.speakerEnabled) return;
    try {
      await _player.stop();
      // Finished = completed or stopped *after* it started playing (ignores the stop just above).
      var started = false;
      final done = _player.onPlayerStateChanged.firstWhere((s) {
        if (s == PlayerState.playing) started = true;
        return started && (s == PlayerState.completed || s == PlayerState.stopped);
      });
      await _player.play(AssetSource('audio/prompts/$name.wav'));
      await done.timeout(const Duration(seconds: 20));
    } catch (_) {
      // Sound blocked or unavailable: the screen still shows the text.
    }
  }

  Future<void> stop() async {
    try {
      await _player.stop();
    } catch (_) {
      // Nothing playing.
    }
  }
}
