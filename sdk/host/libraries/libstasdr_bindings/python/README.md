# stasdr

Python bindings for the STA SDK: control the STA-SDR module and stream I/Q samples
from Python. Needs the STA SDK host library (`libstasdr`) installed.

```python
from stasdr import STASDR, CHANNEL_RX

sdr = STASDR()
rx = sdr.Channel(CHANNEL_RX(0))
rx.frequency = 915_000_000
```

Developer guide: https://searchingthinair.web.app/sdr/docs

License: MIT (see LICENSE.MIT in the SDK's LICENSES directory).
