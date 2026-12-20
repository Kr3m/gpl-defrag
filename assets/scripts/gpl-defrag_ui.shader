// gpl-defrag's menu backgrounds, from NOTQ3L's notq3l_ui.shader with gpl-defrag's names and NOTQ3L's plain
// menuback.jpg (tools/ui/make-ui-theme.py). Names of gpl-defrag's own, so a mounted game's be_ui.shader cannot put
// its art behind the menus.
gfx/be_ui/gd_menuback
{
	nopicmip
	nomipmaps
	{
		map gfx/be_ui/menuback.jpg
	}
}

gfx/be_ui/gd_menubacknologo
{
	nopicmip
	nomipmaps
	{
		map gfx/be_ui/menuback.jpg
		rgbGen const ( 0.45 0.45 0.45 )
	}
}
