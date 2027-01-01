"""Tests for the audio_file component codegen."""

from collections.abc import Callable
from pathlib import Path

import pytest

from esphome.components.audio import AUDIO_FILE_TYPE_ENUM
from esphome.components.audio_file import read_audio_file_and_type


def test_audio_file_is_constant_in_flash(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """The AudioFile is a global constant behind a const pointer, not a placement new."""
    main_cpp = generate_main(component_config_path("audio_file.yaml"))

    assert (
        "static constexpr audio::AudioFile audio_audiofile_id = audio::AudioFile{"
        in main_cpp
    )
    assert (
        "static const audio::AudioFile *const chime = &audio_audiofile_id;" in main_cpp
    )
    assert "new(chime)" not in main_cpp
    assert 'audio_file::add_named_audio_file(chime, "chime");' in main_cpp


@pytest.mark.parametrize(
    ("header", "expected"),
    [
        # ADTS (AAC-LC, 44.1 kHz stereo), without and with a CRC
        (b"\xff\xf1\x50\x80\x2e\x7f\xfc", "ADTS"),
        (b"\xff\xf0\x50\x80\x2e\x7f\xfc", "ADTS"),
        # MPEG-1 Layer III, 128 kbps, 44.1 kHz
        (b"\xff\xfb\x90\x00\x00\x00\x00", "MP3"),
    ],
)
def test_adts_is_not_taken_for_mp3(
    tmp_path: Path, header: bytes, expected: str
) -> None:
    """ADTS and MP3 share a sync word, and puremagic calls both MP3."""
    path = tmp_path / "clip"
    path.write_bytes(header + bytes(500))

    _, file_type = read_audio_file_and_type(
        {"file": {"type": "local", "path": str(path)}}
    )

    assert str(file_type) == str(AUDIO_FILE_TYPE_ENUM[expected])
