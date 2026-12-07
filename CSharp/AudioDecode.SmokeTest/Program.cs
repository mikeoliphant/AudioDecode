// A quick check that the C# wrapper loads the native library and that it decodes: tone.ogg (1 s, 44.1 kHz stereo,
// a 440 Hz sine at half scale on the left, silence on the right; made with ffmpeg's libvorbis), a WAV this program
// writes, and a missing file. CI runs it on every platform against the CMake build (this project) and against the NuGet
// package (package.yml's smoke job builds this file in a consumer project, with tone.ogg).
using AudioDecode;

int failures = 0;

void Check(bool ok, string what)
{
    if (!ok)
    {
        Console.WriteLine($"FAILED: {what}");

        failures++;
    }
}

Console.WriteLine($"AudioDecode {AudioDecoder.LibraryVersion}");

// Ogg Vorbis: the header, the whole decode, then a seek
float[] ogg;

using (var decoder = new AudioDecoder(Path.Combine(AppContext.BaseDirectory, "tone.ogg")))
{
    Console.WriteLine($"tone.ogg: {decoder.Format}, {decoder.SampleRate} Hz, {decoder.Channels} channels, {decoder.NumFrames} frames");

    Check(decoder.Format == AudioFormat.Vorbis, "tone.ogg is Vorbis");
    Check(decoder.SampleRate == 44100, "tone.ogg is 44100 Hz");
    Check(decoder.Channels == 2, "tone.ogg is stereo");
    Check(decoder.NumFrames == 44100, "tone.ogg is 44100 frames");

    ogg = new float[(decoder.NumFrames + 1) * decoder.Channels];

    int frames = decoder.Read(ogg);

    Check(frames == decoder.NumFrames, $"read all of tone.ogg ({frames} frames)");
    Check(decoder.Read(ogg) == 0, "nothing past the end of tone.ogg");

    // The left channel: rising zero crossings count the cycles; the level of a half-scale sine
    int crossings = 0;
    double leftSquares = 0;
    double rightSquares = 0;

    for (int i = 0; i < frames; i++)
    {
        float left = ogg[i * 2];

        if ((i > 0) && (ogg[(i - 1) * 2] < 0) && (left >= 0))
            crossings++;

        leftSquares += left * left;
        rightSquares += ogg[(i * 2) + 1] * ogg[(i * 2) + 1];
    }

    double leftRms = Math.Sqrt(leftSquares / frames);
    double rightRms = Math.Sqrt(rightSquares / frames);

    Console.WriteLine($"tone.ogg: {crossings} cycles, left RMS {leftRms:F3}, right RMS {rightRms:F5}");

    Check(Math.Abs(crossings - 440) <= 2, "440 cycles on the left");
    Check(Math.Abs(leftRms - (0.5 / Math.Sqrt(2))) < 0.02, "a half-scale sine on the left");
    Check(rightRms < 0.001, "silence on the right");

    // A seek gives the same samples as the whole decode
    float[] block = new float[1024 * 2];

    decoder.Seek(22050);

    Check(decoder.Position == 22050, "the position after a seek");
    Check(decoder.Read(block) == 1024, "a read after a seek");
    Check(block.AsSpan().SequenceEqual(ogg.AsSpan(22050 * 2, block.Length)), "the samples after a seek");
}

// WAV: 16-bit stereo, decoded exactly (dr_wav scales by 1/32768)
string wavPath = Path.Combine(Path.GetTempPath(), $"AudioDecode.SmokeTest-{Environment.ProcessId}.wav");

const int wavFrames = 1000;

short[] pcm = new short[wavFrames * 2];

for (int i = 0; i < pcm.Length; i++)
    pcm[i] = (short)((i * 37) - 30000);

using (var writer = new BinaryWriter(File.Create(wavPath)))
{
    writer.Write("RIFF"u8);
    writer.Write(36 + (pcm.Length * 2));
    writer.Write("WAVEfmt "u8);
    writer.Write(16);
    writer.Write((short)1);          // PCM
    writer.Write((short)2);          // channels
    writer.Write(48000);             // sample rate
    writer.Write(48000 * 4);         // bytes per second
    writer.Write((short)4);          // bytes per frame
    writer.Write((short)16);         // bits per sample
    writer.Write("data"u8);
    writer.Write(pcm.Length * 2);

    foreach (short sample in pcm)
        writer.Write(sample);
}

try
{
    using var decoder = new AudioDecoder(wavPath);

    Console.WriteLine($"WAV: {decoder.Format}, {decoder.SampleRate} Hz, {decoder.Channels} channels, {decoder.NumFrames} frames");

    Check((decoder.Format == AudioFormat.Wav) && (decoder.SampleRate == 48000) && (decoder.Channels == 2) && (decoder.NumFrames == wavFrames),
        "the WAV's header");

    float[] wav = new float[pcm.Length];

    Check(decoder.Read(wav) == wavFrames, "read all of the WAV");

    bool exact = true;

    for (int i = 0; i < pcm.Length; i++)
        exact &= wav[i] == (pcm[i] / 32768f);

    Check(exact, "the WAV's samples");
}
finally
{
    File.Delete(wavPath);
}

// A missing file
try
{
    using var decoder = new AudioDecoder(Path.Combine(AppContext.BaseDirectory, "missing.ogg"));

    Check(false, "a missing file throws");
}
catch (DecodeException e)
{
    Console.WriteLine($"Missing file: {e.Message}");

    Check(e.Message.Contains("missing.ogg"), "the error names the file");
}

Console.WriteLine(failures == 0 ? "ok" : $"{failures} failed");

return (failures == 0) ? 0 : 1;
