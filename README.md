
## Color legend

The background color encodes the linear polarization angle "phi".
We map phi to a hue value with:
hue = (phi + 180 degrees) / 360.

Reference mapping (HSV hue -> RGB):

- phi = -180 or +180 degrees  -> hue 0.000 -> red
- phi = -120 degrees          -> hue 0.166 -> yellow
- phi =  -60 degrees          -> hue 0.333 -> green
- phi =    0 degrees          -> hue 0.500 -> cyan
- phi =  +60 degrees          -> hue 0.666 -> blue
- phi = +120 degrees          -> hue 0.833 -> magenta
- back to red near +180 degrees

Arrow:
- The white arrow shows the output electric field direction.
- For vertical input (0, 1), the arrow direction equals (sin(2*theta), cos(2*theta)).

Brightness:
- Ideal half-wave plate preserves intensity, so brightness stays near constant.

Notes:
- Angle "phi" is measured counterclockwise from the positive X axis of the screen.
- Colors in between follow the natural HSV gradient: red -> yellow -> green -> cyan -> blue -> magenta -> red.
