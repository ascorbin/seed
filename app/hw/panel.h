/* Has the panel taken all of the transfer it was given? felucca-bsp can only wait for the answer; OM-2 sends a
 * picture while it draws the next, so it asks. From h1 by Jake Handy (MIT, see licences/h1.txt). Kept apart in
 * app/hw (vendored in fm1.toml) so the build's check for register access still holds for the rest of the app. */
#ifndef OM2_HW_PANEL_H
#define OM2_HW_PANEL_H
static inline int hw_panel_done(void) { return (FM1_LCD_SPI_CON & 0x8000u) != 0u; }
#endif
