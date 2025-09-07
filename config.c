#include <u.h>
#include <libc.h>
#include <draw.h>
#include <thread.h>
#include <cursor.h>
#include <mouse.h>
#include <keyboard.h>
#include <frame.h>
#include <fcall.h>
#include "dat.h"
#include "fns.h"

/* Default colors - used if no config file is found */
ulong default_background = 0x777777FF;
ulong default_back = 0xFFFFFFFF;
ulong default_border = 0x999999FF;
ulong default_text = 0x000000FF;
ulong default_htext = 0x000000FF;
ulong default_high = 0xCCCCCCFF;
ulong default_title = DGreygreen;
ulong default_lighttitle = DPalegreygreen;
ulong default_dhold = DMedblue;
ulong default_lighthold = DGreyblue;
ulong default_palehold = DPalegreyblue;
ulong default_paletext = 0x666666FF;
ulong default_size = DRed;

/* Configurable values */
ulong cfg_background;
ulong cfg_back;
ulong cfg_border;
ulong cfg_text;
ulong cfg_htext;
ulong cfg_high;
ulong cfg_title;
ulong cfg_lighttitle;
ulong cfg_dhold;
ulong cfg_lighthold;
ulong cfg_palehold;
ulong cfg_paletext;
ulong cfg_size;

/* Wallpaper path */
char *wallpaper_path = nil;

/* Scrollbar position */
int scrollbar_right = 0;  /* 0 = left (default), 1 = right */

/* UI configuration */
int cfg_selborder = Selborder;
int cfg_unselborder = Unselborder;
int cfg_scrollwid = Scrollwid;
int cfg_scrollgap = Scrollgap;
int cfg_maxsnarf = MAXSNARF;
int cfg_big = BIG;
int cfg_clicktime = 500;  /* milliseconds */
int cfg_clickdist = 3;    /* pixels */
int cfg_maxtab = 4;
int cfg_stack = STACK;   /* Thread/process stack size */
char *cfg_font = nil;     /* nil = use default font */

int borderwidth = Border;    /* Use Border from dat.h as default */

/* Parse a hex color value */
static ulong
parsecolor(char *s)
{
	ulong color;
	char *e;
	
	if(s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
		color = strtoul(s, &e, 16);
	else
		color = strtoul(s, &e, 10);
	
	/* If it's a 6-digit hex, add the alpha channel */
	if(color <= 0xFFFFFF)
		color = (color << 8) | 0xFF;
	
	return color;
}

/* Parse line of format "key=value" */
static void
parseconfigline(char *line)
{
	char *eq, *val;
	
	eq = strchr(line, '=');
	if(eq == nil)
		return;
		
	*eq = '\0';
	val = eq + 1;
	
	/* Skip whitespace */
	while(*val == ' ' || *val == '\t')
		val++;
		
	/* Skip comments */
	if(*val == '#')
		return;
		
	/* Trim trailing whitespace from key */
	eq--;
	while(eq > line && (*eq == ' ' || *eq == '\t'))
		*eq-- = '\0';
	
	if(strcmp(line, "background") == 0)
		cfg_background = parsecolor(val);
	else if(strcmp(line, "backcolor") == 0)
		cfg_back = parsecolor(val);
	else if(strcmp(line, "bordercolor") == 0)
		cfg_border = parsecolor(val);
	else if(strcmp(line, "textcolor") == 0)
		cfg_text = parsecolor(val);
	else if(strcmp(line, "htextcolor") == 0)
		cfg_htext = parsecolor(val);
	else if(strcmp(line, "highcolor") == 0)
		cfg_high = parsecolor(val);
	else if(strcmp(line, "titlecolor") == 0)
		cfg_title = parsecolor(val);
	else if(strcmp(line, "lighttitlecolor") == 0)
		cfg_lighttitle = parsecolor(val);
	else if(strcmp(line, "holdcolor") == 0)
		cfg_dhold = parsecolor(val);
	else if(strcmp(line, "lightholdcolor") == 0)
		cfg_lighthold = parsecolor(val);
	else if(strcmp(line, "paleholdcolor") == 0)
		cfg_palehold = parsecolor(val);
	else if(strcmp(line, "paletextcolor") == 0)
		cfg_paletext = parsecolor(val);
	else if(strcmp(line, "sizecolor") == 0)
		cfg_size = parsecolor(val);
	else if(strcmp(line, "selborder") == 0)
		cfg_selborder = strtol(val, nil, 0);
	else if(strcmp(line, "unselborder") == 0)
		cfg_unselborder = strtol(val, nil, 0);
	else if(strcmp(line, "borderwidth") == 0)
		borderwidth = strtol(val, nil, 0);
	else if(strcmp(line, "scrollwid") == 0)
		cfg_scrollwid = strtol(val, nil, 0);
	else if(strcmp(line, "scrollgap") == 0)
		cfg_scrollgap = strtol(val, nil, 0);
	else if(strcmp(line, "maxsnarf") == 0)
		cfg_maxsnarf = strtol(val, nil, 0);
	else if(strcmp(line, "windowsizemult") == 0)
		cfg_big = strtol(val, nil, 0);
	else if(strcmp(line, "clicktime") == 0)
		cfg_clicktime = strtol(val, nil, 0);
	else if(strcmp(line, "clickdist") == 0)
		cfg_clickdist = strtol(val, nil, 0);
	else if(strcmp(line, "tabwidth") == 0)
		cfg_maxtab = strtol(val, nil, 0);
	else if(strcmp(line, "stacksize") == 0)
		cfg_stack = strtol(val, nil, 0);
	else if(strcmp(line, "font") == 0) {
		if(cfg_font != nil)
			free(cfg_font);
		cfg_font = strdup(val);
	}
	else if(strcmp(line, "scrollbar") == 0) {
		if(strcmp(val, "right") == 0 || strcmp(val, "1") == 0)
			scrollbar_right = 1;
		else
			scrollbar_right = 0;
	}
	else if(strcmp(line, "wallpaper") == 0) {
		if(wallpaper_path != nil)
			free(wallpaper_path);
		wallpaper_path = strdup(val);
	}
}

/* Initialize to defaults */
void
configinit(void)
{
	cfg_background = default_background;
	cfg_back = default_back;
	cfg_border = default_border;
	cfg_text = default_text;
	cfg_htext = default_htext;
	cfg_high = default_high;
	cfg_title = default_title;
	cfg_lighttitle = default_lighttitle;
	cfg_dhold = default_dhold;
	cfg_lighthold = default_lighthold;
	cfg_palehold = default_palehold;
	cfg_paletext = default_paletext;
	cfg_size = default_size;
	scrollbar_right = 0;  /* Default to left side scrollbar */
	
	/* Reset UI configuration to defaults */
	cfg_selborder = Selborder;
	cfg_unselborder = Unselborder;
	cfg_scrollwid = Scrollwid;
	cfg_scrollgap = Scrollgap;
	cfg_maxsnarf = MAXSNARF;
	cfg_big = BIG;
	cfg_clicktime = 500;
	cfg_clickdist = 3;
	cfg_maxtab = 4;
	cfg_stack = STACK;
	
	if(cfg_font != nil) {
		free(cfg_font);
		cfg_font = nil;
	}
}

/* Load a config file */
int
loadconfig(char *path)
{
	int fd, i;
	char buf[4096];
	char *lines[128];
	char *p, *start;
	int nlines;
	
	/* Start with defaults */
	configinit();
	
	/* If no config file specified, use defaults */
	if(path == nil)
		return 0;
	
	fd = open(path, OREAD);
	if(fd < 0)
		return -1;
	
	i = read(fd, buf, sizeof(buf)-1);
	close(fd);
	
	if(i <= 0)
		return -1;
	
	buf[i] = '\0';
	
	/* Split into lines */
	nlines = 0;
	start = buf;
	for(p = buf; *p; p++) {
		if(*p == '\n') {
			*p = '\0';
			if(p > start && *(p-1) == '\r')  /* Handle DOS line endings */
				*(p-1) = '\0';
			if(nlines < nelem(lines))
				lines[nlines++] = start;
			start = p + 1;
		}
	}
	
	/* Process each line */
	for(i = 0; i < nlines; i++) {
		/* Skip comments and empty lines */
		if(lines[i][0] == '#' || lines[i][0] == '\0')
			continue;
		parseconfigline(lines[i]);
	}
	
	return 0;
}