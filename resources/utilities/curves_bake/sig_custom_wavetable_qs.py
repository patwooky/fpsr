import numpy as np
import matplotlib.pyplot as plt

# 1024-point normalized cycle [0.0, 1.0)
N = 1024
i = np.arange(N)
two_pi = 2.0 * np.pi

# Canonical Sine for visual reference: unipolar [0.0, 1.0]
sine_lut = 0.5 + 0.5 * np.sin(two_pi * i / N)

# Proposed FPS-R Signature Wavetable:
# Asymmetric, rich-harmonic wave (fundamental + 2nd harmonic with phase skew)
raw_sig = 0.5 + 0.35 * np.sin(two_pi * i / N) + 0.15 * np.sin(2.0 * two_pi * i / N + 0.5)

# Strictly normalized to [0.0, 1.0] unipolar range
sig_lut = (raw_sig - raw_sig.min()) / (raw_sig.max() - raw_sig.min())

# Plotting
plt.figure(figsize=(10, 4.5), dpi=120)
plt.plot(i, sine_lut, label="Canonical Sine (fpsr_sine_lut_1024)", color="#4A90E2", linestyle="--", linewidth=1.5)
plt.plot(i, sig_lut, label="Proposed Signature Wavetable (fpsr_signature_lut_1024)", color="#E94E77", linewidth=2.0)

plt.title("FPS-R Built-in Wavetable Comparison (1024 Points, 1 Period)", fontsize=12, fontweight="bold")
plt.xlabel("Sample Index (0 to 1023)")
plt.ylabel("Normalized Amplitude [0.0, 1.0]")
plt.ylim(-0.05, 1.05)
plt.grid(True, linestyle=":", alpha=0.6)
plt.legend(loc="upper right")
plt.tight_layout()
plt.show()