/* CMS_VARIANT CMT_VIEW_W */
#define CMT_VIEW_W 20
#define CMT_VIEW_H 16
/* CMS_END_VARIANT */
/* CMS_VARIANT CMT_CAMERA */
    if (sx > 96 && cm.cam_x < CMT_W - CMT_VIEW_W) { ++cm.cam_x; cm.dirty = 1; }
    else if (sx < 56 && cm.cam_x > 0) { --cm.cam_x; cm.dirty = 1; }
    if (sy > 72 && cm.cam_y < CMT_H - CMT_VIEW_H) { ++cm.cam_y; cm.dirty = 1; }
/* CMS_END_VARIANT */
