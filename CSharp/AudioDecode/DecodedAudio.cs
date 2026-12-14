namespace AudioDecode
{
    /// <summary>
    /// A whole file's audio, as AudioDecoder.DecodeFile() reads it
    /// </summary>
    public class DecodedAudio
    {
        public DecodedAudio(float[] samples, int sampleRate, int channels, AudioFormat format)
        {
            ArgumentNullException.ThrowIfNull(samples);
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(sampleRate);
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(channels);

            Samples = samples;
            SampleRate = sampleRate;
            Channels = channels;
            Format = format;
        }

        /// <summary>
        /// The samples, interleaved by frame (for stereo: left, right, left, right ...)
        /// </summary>
        public float[] Samples { get; }

        public int SampleRate { get; }

        public int Channels { get; }

        /// <summary>
        /// The format of the file it was decoded from
        /// </summary>
        public AudioFormat Format { get; }

        /// <summary>
        /// The length in frames
        /// </summary>
        public long NumFrames => Samples.Length / Channels;

        /// <summary>
        /// The length in seconds
        /// </summary>
        public double Duration => (double)NumFrames / SampleRate;
    }
}
