/* Host fixture only; uses host ABI, not RV32 binary records. */
#include <stdint.h>
#define TOUCH_DOWN 1
#define TOUCH_MOVE 2
#define TOUCH_UP 4
#define TOUCH_POS_VALID 16
struct touch_point_s { uint8_t id,flags; int16_t x,y,h,w; uint16_t gesture,pressure; uint64_t timestamp; };
struct touch_sample_s { int npoints; struct touch_point_s point[1]; };
#define SIZEOF_TOUCH_SAMPLE_S(n) (sizeof(struct touch_sample_s)+((n)-1)*sizeof(struct touch_point_s))
