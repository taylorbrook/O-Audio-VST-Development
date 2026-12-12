# O-AmbiComp — Listening material (Stage 4, T15)

Files are in `~/Desktop/O-AmbiComp-verify/listening/`. No audio is in the repo. Licences are as returned by the hosting record on 2026-12-11 (Zenodo record API `metadata.license`, Phaidra object API `dc_license`). Headers were read with `afinfo`; all files are 48 kHz, 24-bit PCM.

| Order | File | Channels | Length | Source | Licence | SHA-256 |
|---|---|---|---|---|---|---|
| 1 | `Karinding-Panning_Cl.WAV` | 4 | 28.5 s | Karinding first-order Ambisonics recordings, Zenodo record 24384943, DOI 10.5281/zenodo.24384943 (`Panning_Cl.WAV`) | CC BY 4.0 | `977f1e3393a9c5aea58a9f935444f36c3c517290185943f6605695672423d511` |
| 1 | `Karinding-Closed-Mouth_St.WAV` | 4 | 37.5 s | same record (`Closed-Mouth_St.WAV`) | CC BY 4.0 | `7bc7a6009bd5ca3b0ebc14022922a4d1ae8f17aa6acbcf60c7b689c5a83e52f4` |
| 3 | `Phaidra-Trainstation-1_ambi3_Zylia.wav` | 16 | 52.7 s | IEM / sonible Ambient Scene Database, "Ambience recording - Trainstation (Main station Graz)", `https://phaidra.kug.ac.at/o:104735` (`Trainstation-1_ambi3_Zylia.wav` from `Trainstation_Hauptbahnhof.zip`) | Public Domain Mark 1.0 | `1cd71fe6c360605506f11f4f894ba3d306fd58202008e273d864fffa22167d00` |
| 4 | `EigenScape-BusyStreet.1.wav` | 25 | 600 s | EigenScape, Zenodo record 2628463, DOI 10.5281/zenodo.2628463 (`BusyStreet.1.wav`, taken from `BusyStreet.zip` by range requests) | CC BY 4.0 | `240306dd9cde9a3686201c1f5f27bcf65cecfe5b9bb632d4cf427eea3ccb52a3` |
| 5 | `Synthetic-order5-36ch.wav` | 36 | 20 s | synthetic, `make_synthetic.py` in the same folder | own work | `307457dc794b101ec7d63b114af9c5f90fe565468c34985fb61c3585755fdcca` |
| 6 | `Synthetic-order6-49ch.wav` | 49 | 20 s | synthetic | own work | `b0e17cbd221d2a282df071241338f5d73725e40fa519f1a620908b86850048ce` |
| 7 | `Synthetic-order7-64ch.wav` | 64 | 20 s | synthetic | own work | `69679c346e2c80b961d3a7e3cf6077f3907185ca85271c0656fa12d46750de6e` |

## Attribution

- **Karinding:** H. I. Midyanti et al., "Karinding first-order Ambisonics recordings: four playing techniques, with analysis outputs and code", Zenodo, DOI 10.5281/zenodo.24384943, CC BY 4.0. Both downloads match the SHA-256 in the record's `audio_manifest.csv` and the record's MD5. AmbiX (ACN / SN3D; W, Y, Z, X) as stated in the record's README.
- **Phaidra:** recorded by Elisabeth Frauscher; sonible GmbH / IEM (Kunstuniversität Graz). Public Domain Mark 1.0; attribution is not required and is given anyway. Zip MD5 `7dc7155bb1e356e66026e90b9f5b2b27`.
- **EigenScape:** M. C. Green and D. Murphy, "EigenScape", Zenodo, DOI 10.5281/zenodo.2628463, CC BY 4.0. ACN / SN3D, fourth order, as stated by the record. The file was extracted from the zip (deflate, CRC checked by the extractor); the record publishes a checksum for the zip only, not for the file.

## Notes

- **Karinding README.** The record is public under CC BY 4.0, but its README still carries unfilled author placeholders, one of them a reminder to confirm the performer's consent to open release, with the Blowing takes named. The two takes used here are Panning and Closed-mouth; the Blowing takes were not downloaded.
- **Phaidra channel order (unstated on the page): measured as ACN / SN3D.**
  - *Order:* in the 0.8–3.5 kHz band, the order-2 channels were predicted from the first-order direction of each energetic time-frequency bin. With ACN for both orders the five channels correlate with the prediction at +0.31 / +0.05 / +0.12 / +0.21 / +0.23; with Furse-Malham for either order every figure is within ±0.12 of zero (49 714 bins).
  - *Normalisation:* first-order channels read −5.0 dB re W in that band, against −4.6 dB for the EigenScape file (SN3D stated) and −4.8 dB for an ideal diffuse field in SN3D; N3D would read about 0 dB.
  - The file is used as delivered. The truncated-EigenScape fallback of the plan is not needed.
- **Orders 5–7 are synthetic (D8).** No real recording above fourth order with a passing licence was found. The plan asked for encodes of the harness stimuli; these are written by a standalone script instead (the harness has no WAV writer for the session): a circling percussive source with an 18 dB level spread, a fixed swelling tone, slow low thuds on an overhead arc and a −36 dB bed of 24 noise directions, encoded in ACN / SN3D with W peaking at −3 dBFS. The script checks that the squared harmonics of each order sum to 1 (worst 1.3e-15). Headers are WAVE_FORMAT_EXTENSIBLE with no speaker mask.
- **Size:** the EigenScape file is 2.16 GB; the whole folder is about 2.7 GB.
