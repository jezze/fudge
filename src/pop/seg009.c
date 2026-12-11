/*
SDLPoP, a port/conversion of the DOS game Prince of Persia.
Copyright (C) 2013-2025  Dávid Nagy

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.

The authors of this program may be contacted at https://forum.princed.org
*/

#include "common.h"
#include "glue.h"

/* Most functions in this file are different from those in the original game. */

void sdlperror(const char* header) {
}

/* fudge: every file lives in one data directory (port.c resolves the paths) */
bool file_exists(const char* filename) {
	return port_exists(filename);
}

dat_type* dat_chain_ptr = NULL;

char last_text_input;

/* seg009:000D */
int read_key() {
	/* stub */
	int key = last_key_scancode;
	last_key_scancode = 0;
	return key;
}

/* seg009:019A */
void clear_kbd_buf() {
	/* stub */
	last_key_scancode = 0;
	last_text_input = 0;
}

/* seg009:040A */
word prandom(word max) {
	if (!seed_was_init) {
		/* init from current time */
		random_seed = (dword)time(NULL);
		seed_was_init = 1;
	}
	random_seed = random_seed * 214013 + 2531011;
	return (random_seed >> 16) % (max + 1);
}

/* seg009:0467 */
int round_xpos_to_byte(int xpos,int round_direction) {
	/* stub */
	return xpos;
}

/* seg009:0C7A */
void quit(int exit_code) {
	restore_stuff();
	exit(exit_code);
}

/* seg009:0C90 */
void restore_stuff() {
	SDL_Quit();
}

/* seg009:0E33 */
int key_test_quit() {
	word key = read_key();
	if (key == (SDL_SCANCODE_Q | WITH_CTRL)) { /* Ctrl+Q */

		#ifdef USE_REPLAY
		if (recording) save_recorded_replay_dialog();
		#endif
		#ifdef USE_MENU
		if (is_menu_shown) menu_was_closed();
		#endif

		quit(0);
	}
	return key;
}

/* seg009:0E54 */
const char* check_param(const char* param) {
	short arg_index;
	/* stub */
	for (arg_index = 1; arg_index < g_argc; ++arg_index) {
		int i;
		bool curr_arg_has_one_subparam;

		char* curr_arg = g_argv[arg_index];
		/* List of params that expect a specifier ('sub-') arg directly after it (e.g. the mod's name, after "mod" arg) */
		/* Such sub-args may conflict with the normal params (so, we should 'skip over' them) */
		static const char params_with_one_subparam[][16] = { "mod", "validate", /*...*/ };

		/* Filenames (e.g. replays) should never be a valid 'normal' param so we should skip these to prevent conflicts. */
		/* We can lazily distinguish filenames from non-filenames by checking whether they have a dot in them. */
		/* (Assumption: all relevant files, e.g. replay files, have some file extension anyway) */
		if (strchr(curr_arg, '.') != NULL) {
			continue;
		}

		curr_arg_has_one_subparam = false;
		for (i = 0; i < COUNT(params_with_one_subparam); ++i) {
			if (strncasecmp(curr_arg, params_with_one_subparam[i], strlen(params_with_one_subparam[i])) == 0) {
				curr_arg_has_one_subparam = true;
				break;
			}
		}

		if (curr_arg_has_one_subparam) {
			/* Found an arg that has one sub-param, so we want to: */
			/* 1: skip over the next arg                (if we are NOT checking for this specific param) */
			/* 2: return a pointer below to the SUB-arg (if we ARE checking for this specific param) */
			++arg_index;
			if (!(arg_index < g_argc)) return NULL; /* not enough arguments */
		}

		if (/*strnicmp*/strncasecmp(curr_arg, param, strlen(param)) == 0) {
			return g_argv[arg_index];
		}
	}
	return NULL;
}

/* seg009:0EDF */
int pop_wait(int timer_index,int time) {
	start_timer(timer_index, time);
	return do_wait(timer_index);
}

/* fudge: "X" and "data/X" name the same file (port.c), so there is only one place to look */
static FILE* open_dat_from_root_or_data_dir(const char* filename) {
	return fopen(filename, "rb");
}

int showmessage(char *text);

/* seg009:0F58 */
dat_type* open_dat(const char* filename, int optional) {
	dat_header_type dat_header;
	dat_table_type* dat_table;
	dat_type* pointer;
	FILE* fp = NULL;
	if (!use_custom_levelset) {
		fp = open_dat_from_root_or_data_dir(filename);
	}
	else {
		/* Don't complain about missing data files if we are only looking in the mod folder, because they might exist in the data folder. */
		/* (This is possible only if open_dat() was called by load_all_sounds().) */
		if (!skip_mod_data_files && skip_normal_data_files) optional = 1;

		if (fp == NULL && !skip_normal_data_files) {
			fp = open_dat_from_root_or_data_dir(filename);
		}
	}
	dat_table = NULL;

	pointer = (dat_type*) calloc(1, sizeof(dat_type));
	strncpy(pointer->filename, filename, sizeof(pointer->filename) - 1);
	pointer->next_dat = dat_chain_ptr;
	dat_chain_ptr = pointer;

	if (fp != NULL) {
		if (fread(&dat_header, 6, 1, fp) != 1)
			goto failed;
		dat_table = (dat_table_type*) malloc(SDL_SwapLE16(dat_header.table_size));
		if (dat_table == NULL ||
		    fseek(fp, SDL_SwapLE32(dat_header.table_offset), SEEK_SET) ||
		    fread(dat_table, SDL_SwapLE16(dat_header.table_size), 1, fp) != 1)
			goto failed;
		pointer->handle = fp;
		pointer->dat_table = dat_table;
	} else if (optional == 0) {
		size_t len;
		char foldername[POP_MAX_PATH];
		/* showmessage will crash if we call it before certain things are initialized! */
		/* Solution: In pop_main(), I moved the first open_dat() call after init_copyprot_dialog(). */
		/* / * */
		/* There is no DAT file, verify whether the corresponding directory exists. */
		char filename_no_ext[POP_MAX_PATH];
		/* strip the .DAT file extension from the filename (use folders simply named TITLE, KID, VPALACE, etc.) */
		strncpy(filename_no_ext, pointer->filename, sizeof(filename_no_ext));
		len = strlen(filename_no_ext);
		if (len >= 5 && filename_no_ext[len-4] == '.') {
			filename_no_ext[len-4] = '\0'; /* terminate, so ".DAT" is deleted from the filename */
		}
		cstring_write_fmt(foldername, sizeof(foldername), 0, "data/%s\\0", filename_no_ext);
		if (!port_isdirectory(foldername)) {
			char error_message[256];
			cstring_write_fmt(error_message, sizeof(error_message), 0, "Cannot find a required data file: %s or folder: %s\nPress any key to quit.\\0", filename, foldername);
			if (onscreen_surface_ != NULL && copyprot_dialog != NULL) { /* otherwise showmessage will crash */
				showmessage(error_message);
				quit(1);
			}
		}
		/* * / */
	}
out:
	/* stub */
	return pointer;
failed:
	if (fp)
		fclose(fp);
	if (dat_table)
		free(dat_table);
	goto out;
}

/* seg009:9CAC */
void set_loaded_palette(dat_pal_type* palette_ptr) {
	int dest_row;
	int dest_index;
	int source_row;
	for (dest_row = dest_index = source_row = 0; dest_row < 16; ++dest_row, dest_index += 0x10) {
		if (palette_ptr->row_bits & (1 << dest_row)) {
			set_pal_arr(dest_index, 16, palette_ptr->vga + source_row*0x10);
			++source_row;
		}
	}
}

/* data:3356 */
word chtab_palette_bits = 1;

/* seg009:104E */
chtab_type* load_sprites_from_file(int resource,int palette_bits, int quit_on_error) {
	dat_pal_type* pal_ptr;
	int n_images;
	size_t alloc_size;
	chtab_type* chtab;
	int i;
	/*int has_palette_bits = 1; */
	dat_shpl_type* shpl = (dat_shpl_type*) load_from_opendats_alloc(resource, "pal", NULL, NULL);
	if (shpl == NULL) {
		if (quit_on_error) {
			char error_message[256];
			/* Unfortunately we don't know at this point which data file is missing. So we use the name of the last opened DAT file. */
			/* It's also possible that the DAT file exists and it just doesn't contain the needed resource. */
			cstring_write_fmt(error_message, sizeof(error_message), 0, "Can't load sprites from resource %i.\nThe last opened data file is: %s\nPress any key to quit.\\0", &resource, dat_chain_ptr->filename);
			showmessage(error_message);
			quit(1);
		}
		return NULL;
	}

	pal_ptr = &shpl->palette;
	if (graphics_mode == gmMcgaVga) {
		if (palette_bits == 0) {
			/*
			palette_bits = add_palette_bits(pal_ptr->n_colors);
			if (palette_bits == 0) {
				quit(1);
			}
			*/
		} else {
			chtab_palette_bits |= palette_bits;
			/*has_palette_bits = 0; */
		}
		pal_ptr->row_bits = palette_bits;
	}

	n_images = shpl->n_images;
	alloc_size = sizeof(chtab_type) + sizeof(void *) * n_images;
	chtab = (chtab_type*) malloc(alloc_size);
	memset(chtab, 0, alloc_size);
	chtab->images = (image_type**) (chtab + 1);
	chtab->n_images = n_images;
	for (i = 1; i <= n_images; i++) {
		SDL_Surface* image = load_image(resource + i, pal_ptr);
/*		if (image == NULL) printf(" failed"); */
		if (image != NULL) {
/*
			if (SDL_SetSurfaceAlphaMod(image, 0) != 0) {
				sdlperror("load_sprites_from_file: SDL_SetAlpha");
				quit(1);
			}
*/
			/*
			if (SDL_SetColorKey(image, SDL_SRCCOLORKEY, 0) != 0) {
				sdlperror("load_sprites_from_file: SDL_SetColorKey");
				quit(1);
			}
			*/
		}
/*		printf("\n"); */
		chtab->images[i-1] = image;
	}
	set_loaded_palette(pal_ptr);
	return chtab;
}

/* seg009:11A8 */
void free_chtab(chtab_type *chtab_ptr) {
	image_type* curr_image;
	word n_images;
	word id;
	if (graphics_mode == gmMcgaVga && chtab_ptr->has_palette_bits) {
		chtab_palette_bits &= ~ chtab_ptr->chtab_palette_bits;
	}
	n_images = chtab_ptr->n_images;
	for (id = 0; id < n_images; ++id) {
		curr_image = chtab_ptr->images[id];
		if (curr_image) {
			SDL_FreeSurface(curr_image);
		}
	}
	free(chtab_ptr);
}

/* seg009:8CE6 */
void decompress_rle_lr(byte* destination,const byte* source,int dest_length) {
	const byte* src_pos = source;
	byte* dest_pos = destination;
	short rem_length = dest_length;
	while (rem_length) {
		sbyte count = *src_pos;
		src_pos++;
		if (count >= 0) { /* copy */
			++count;
			do {
				*dest_pos = *src_pos;
				dest_pos++;
				src_pos++;
				--rem_length;
				--count;
			} while (count && rem_length);
		} else { /* repeat */
			byte al = *src_pos;
			src_pos++;
			count = -count;
			do {
				*dest_pos = al;
				dest_pos++;
				--rem_length;
				--count;
			} while (count && rem_length);
		}
	}
}

/* seg009:8D1C */
void decompress_rle_ud(byte* destination,const byte* source,int dest_length,int width,int height) {
	short rem_height = height;
	const byte* src_pos = source;
	byte* dest_pos = destination;
	short rem_length = dest_length;
	--dest_length;
	--width;
	while (rem_length) {
		sbyte count = *src_pos;
		src_pos++;
		if (count >= 0) { /* copy */
			++count;
			do {
				*dest_pos = *src_pos;
				dest_pos++;
				src_pos++;
				dest_pos += width;
				--rem_height;
				if (rem_height == 0) {
					dest_pos -= dest_length;
					rem_height = height;
				}
				--rem_length;
				--count;
			} while (count && rem_length);
		} else { /* repeat */
			byte al = *src_pos;
			src_pos++;
			count = -count;
			do {
				*dest_pos = al;
				dest_pos++;
				dest_pos += width;
				--rem_height;
				if (rem_height == 0) {
					dest_pos -= dest_length;
					rem_height = height;
				}
				--rem_length;
				--count;
			} while (count && rem_length);
		}
	}
}

/* seg009:90FA */
byte* decompress_lzg_lr(byte* dest,const byte* source,int dest_length) {
	byte* window_pos;
	short remaining;
	byte* window_end;
	const byte* source_pos;
	byte* dest_pos;
	word mask;
	byte* window = (byte*) malloc(0x400);
	if (window == NULL) return NULL;
	memset(window, 0, 0x400);
	window_pos = window + 0x400 - 0x42; /* bx */
	remaining = dest_length; /* cx */
	window_end = window + 0x400; /* dx */
	source_pos = source;
	dest_pos = dest;
	mask = 0;
	do {
		mask >>= 1;
		if ((mask & 0xFF00) == 0) {
			mask = *source_pos | 0xFF00;
			source_pos++;
		}
		if (mask & 1) {
			*window_pos = *dest_pos = *source_pos;
			window_pos++;
			dest_pos++;
			source_pos++;
			if (window_pos >= window_end) window_pos = window;
			--remaining;
		} else {
			byte* copy_source;
			byte copy_length;
			word copy_info = *source_pos;
			source_pos++;
			copy_info = (copy_info << 8) | *source_pos;
			source_pos++;
			copy_source = window + (copy_info & 0x3FF);
			copy_length = (copy_info >> 10) + 3;
			do {
				*window_pos = *dest_pos = *copy_source;
				window_pos++;
				dest_pos++;
				copy_source++;
				if (copy_source >= window_end) copy_source = window;
				if (window_pos >= window_end) window_pos = window;
				--remaining;
				--copy_length;
			} while (remaining && copy_length);
		}
	} while (remaining);
/*	end: */
	free(window);
	return dest;
}

/* seg009:91AD */
byte* decompress_lzg_ud(byte* dest,const byte* source,int dest_length,int stride,int height) {
	byte* window_pos;
	short remaining;
	byte* window_end;
	const byte* source_pos;
	byte* dest_pos;
	word mask;
	short dest_end;
	byte* window = (byte*) malloc(0x400);
	if (window == NULL) return NULL;
	memset(window, 0, 0x400);
	window_pos = window + 0x400 - 0x42; /* bx */
	remaining = height; /* cx */
	window_end = window + 0x400; /* dx */
	source_pos = source;
	dest_pos = dest;
	mask = 0;
	dest_end = dest_length - 1;
	do {
		mask >>= 1;
		if ((mask & 0xFF00) == 0) {
			mask = *source_pos | 0xFF00;
			source_pos++;
		}
		if (mask & 1) {
			*window_pos = *dest_pos = *source_pos;
			window_pos++;
			source_pos++;
			dest_pos += stride;
			--remaining;
			if (remaining == 0) {
				dest_pos -= dest_end;
				remaining = height;
			}
			if (window_pos >= window_end) window_pos = window;
			--dest_length;
		} else {
			byte* copy_source;
			byte copy_length;
			word copy_info = *source_pos;
			source_pos++;
			copy_info = (copy_info << 8) | *source_pos;
			source_pos++;
			copy_source = window + (copy_info & 0x3FF);
			copy_length = (copy_info >> 10) + 3;
			do {
				*window_pos = *dest_pos = *copy_source;
				window_pos++;
				copy_source++;
				dest_pos += stride;
				--remaining;
				if (remaining == 0) {
					dest_pos -= dest_end;
					remaining = height;
				}
				if (copy_source >= window_end) copy_source = window;
				if (window_pos >= window_end) window_pos = window;
				--dest_length;
				--copy_length;
			} while (dest_length && copy_length);
		}
	} while (dest_length);
/*	end: */
	free(window);
	return dest;
}

/* seg009:938E */
void decompr_img(byte* dest,const image_data_type* source,int decomp_size,int cmeth, int stride) {
	switch (cmeth) {
		case 0: /* RAW left-to-right */
			memcpy(dest, IMAGE_DATA(source), decomp_size);
		break;
		case 1: /* RLE left-to-right */
			decompress_rle_lr(dest, IMAGE_DATA(source), decomp_size);
		break;
		case 2: /* RLE up-to-down */
			decompress_rle_ud(dest, IMAGE_DATA(source), decomp_size, stride, SDL_SwapLE16(source->height));
		break;
		case 3: /* LZG left-to-right */
			decompress_lzg_lr(dest, IMAGE_DATA(source), decomp_size);
		break;
		case 4: /* LZG up-to-down */
			decompress_lzg_ud(dest, IMAGE_DATA(source), decomp_size, stride, SDL_SwapLE16(source->height));
		break;
	}
}

int calc_stride(image_data_type* image_data) {
	int width = SDL_SwapLE16(image_data->width);
	int flags = SDL_SwapLE16(image_data->flags);
	int depth = ((flags >> 12) & 7) + 1;
	return (depth * width + 7) / 8;
}

byte* conv_to_8bpp(byte* in_data, int width, int height, int stride, int depth) {
	int y;
	byte* out_data = (byte*) malloc(width * height);
	int pixels_per_byte = 8 / depth;
	int mask = (1 << depth) - 1;
	for (y = 0; y < height; ++y) {
		int x_byte;
		int x_pixel;
		byte* in_pos = in_data + y*stride;
		byte* out_pos = out_data + y*width;
		for (x_pixel = 0, x_byte = 0; x_byte < stride; ++x_byte) {
			int pixel_in_byte;
			byte v = *in_pos;
			int shift = 8;
			for (pixel_in_byte = 0; pixel_in_byte < pixels_per_byte && x_pixel < width; ++pixel_in_byte, ++x_pixel) {
				shift -= depth;
				*out_pos = (v >> shift) & mask;
				++out_pos;
			}
			++in_pos;
		}
	}
	return out_data;
}

image_type* decode_image(image_data_type* image_data, dat_pal_type* palette) {
	int width;
	int flags;
	int depth;
	int cmeth;
	int stride;
	int dest_size;
	byte* dest;
	byte* image_8bpp;
	image_type* image;
	int y;
	SDL_Color colors[16];
	int i;
	int height = SDL_SwapLE16(image_data->height);
	if (height == 0) return NULL;
	width = SDL_SwapLE16(image_data->width);
	flags = SDL_SwapLE16(image_data->flags);
	depth = ((flags >> 12) & 7) + 1;
	cmeth = (flags >> 8) & 0x0F;
	stride = calc_stride(image_data);
	dest_size = stride * height;
	dest = (byte*) malloc(dest_size);
	memset(dest, 0, dest_size);
	decompr_img(dest, image_data, dest_size, cmeth, stride);
	image_8bpp = conv_to_8bpp(dest, width, height, stride, depth);
	free(dest); dest = NULL;
	image = SDL_CreateRGBSurface(0, width, height, 8, 0, 0, 0, 0);
	if (image == NULL) {
		sdlperror("decode_image: SDL_CreateRGBSurface");
		quit(1);
	}
	if (SDL_LockSurface(image) != 0) {
		sdlperror("decode_image: SDL_LockSurface");
	}
	for (y = 0; y < height; ++y) {
		/* fill image with data */
		memcpy((byte*)image->pixels + y*image->pitch, image_8bpp + y*width, width);
	}
	SDL_UnlockSurface(image);

	free(image_8bpp); image_8bpp = NULL;
	for (i = 0; i < 16; ++i) {
		colors[i].r = palette->vga[i].r << 2;
		colors[i].g = palette->vga[i].g << 2;
		colors[i].b = palette->vga[i].b << 2;
		colors[i].a = SDL_ALPHA_OPAQUE;   /* SDL2's SDL_Color has a fourth alpha component */
	}
	/* Force 0th color to be black for non-transparent blitters. (hitpoints, shadow) */
	/* This is needed to remove the colored rectangles around hitpoints and the shadow, when using Brain's SNES graphics for example. */
	colors[0].r = 0;
	colors[0].g = 0;
	colors[0].b = 0;
	colors[0].a = SDL_ALPHA_TRANSPARENT;
	SDL_SetPaletteColors(image->format->palette, colors, 0, 16); /* SDL_SetColors = deprecated */
	return image;
}

/* seg009:121A */
image_type* load_image(int resource_id, dat_pal_type* palette) {
	/* stub */
	data_location result;
	int size;
	void* image_data = load_from_opendats_alloc(resource_id, "png", &result, &size);
	image_type* image = NULL;
	switch (result) {
		case data_none:
			return NULL;
		break;
		case data_DAT: { /* DAT */
			image = decode_image((image_data_type*) image_data, palette);
		} break;
		case data_directory: { /* directory */
			image = SDL_LoadPNG(image_data, size);
		} break;
	}
	if (image_data != NULL) free(image_data);


	if (image != NULL) {
		/* should immediately start using the onscreen pixel format, so conversion will not be needed */

		if (SDL_SetColorKey(image, SDL_TRUE, 0) != 0) { /*sdl 1.2: SDL_SRCCOLORKEY */
			sdlperror("load_image: SDL_SetColorKey");
			quit(1);
		}
/*		printf("bpp = %d\n", image->format->BitsPerPixel); */
/*
		if (SDL_SetSurfaceAlphaMod(image, 0) != 0) { //sdl 1.2: SDL_SetAlpha removed
			sdlperror("load_image: SDL_SetAlpha");
			quit(1);
		}
*/
/*		image_type* colored_image = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ARGB8888, 0); */
/*		if (!colored_image) { */
/*			sdlperror("load_image: SDL_ConvertSurfaceFormat"); */
/*			quit(1); */
/*		} */
/*		SDL_FreeSurface(image); */
/*		image = colored_image; */
	}
	return image;
}

/* seg009:13C4 */
void draw_image_transp(image_type* image,image_type* mask,int xpos,int ypos) {
	if (graphics_mode == gmMcgaVga) {
		draw_image_transp_vga(image, xpos, ypos);
	} else {
		/* ... */
	}
}

/* seg009:157E */
/* fudge: keyboard only */
int set_joy_mode() {
	is_joyst_mode = 0;
	is_keyboard_mode = 1;
	return is_joyst_mode;
}

/* seg009:178B */
surface_type* make_offscreen_buffer(const rect_type* rect) {
	/* stub */
#ifndef USE_ALPHA
	/* Bit order matches onscreen buffer, good for fading. */
	return SDL_CreateRGBSurface(0, rect->right, rect->bottom, 24, Rmsk, Gmsk, Bmsk, 0);
#else
	return SDL_CreateRGBSurface(0, rect->right, rect->bottom, 32, Rmsk, Gmsk, Bmsk, Amsk);
#endif
	/*return surface; */
}

/* seg009:17BD */
void free_surface(surface_type* surface) {
	SDL_FreeSurface(surface);
}

/* seg009:17EA */
void free_peel(peel_type* peel_ptr) {
	SDL_FreeSurface(peel_ptr->peel);
	free(peel_ptr);
}

/* seg009:182F */
void set_hc_pal() {
	/* stub */
	if (graphics_mode == gmMcgaVga) {
		set_pal_arr(0, 16, custom->vga_palette);
	} else {
		/* ... */
	}
}

/* seg009:2446 */
void flip_not_ega(byte* memory,int height,int stride) {
	short rem_rows;
	byte* row_buffer = (byte*) malloc(stride);
	byte* top_ptr;
	byte* bottom_ptr;
	bottom_ptr = top_ptr = memory;
	bottom_ptr += (height - 1) * stride;
	rem_rows = height >> 1;
	do {
		memcpy(row_buffer, top_ptr, stride);
		memcpy(top_ptr, bottom_ptr, stride);
		memcpy(bottom_ptr, row_buffer, stride);
		top_ptr += stride;
		bottom_ptr -= stride;
		--rem_rows;
	} while (rem_rows);
	free(row_buffer);
}

/* seg009:19B1 */
void flip_screen(surface_type* surface) {
	/* stub */
	if (graphics_mode != gmEga) {
		if (SDL_LockSurface(surface) != 0) {
			sdlperror("flip_screen: SDL_LockSurface");
			quit(1);
		}
		flip_not_ega((byte*) surface->pixels, surface->h, surface->pitch);
		SDL_UnlockSurface(surface);
	} else {
		/* ... */
	}
}

#ifndef USE_FADE
/* seg009:19EF */
void fade_in_2(surface_type* source_surface,int which_rows) {
	/* stub */
	method_1_blit_rect(onscreen_surface_, source_surface, &screen_rect, &screen_rect, 0);
}

/* seg009:1CC9 */
void fade_out_2(int rows) {
	/* stub */
}
#endif /* USE_FADE */

/* seg009:2288 */
void draw_image_transp_vga(image_type* image,int xpos,int ypos) {
	/* stub */
	method_6_blit_img_to_scr(image, xpos, ypos, blitters_10h_transp);
}

#ifdef USE_TEXT


/*const*/ byte hc_font_data[] = {
0x20,0x83,0x07,0x00,0x02,0x00,0x01,0x00,0x01,0x00,0xD2,0x00,0xD8,0x00,0xE5,0x00,
0xEE,0x00,0xFA,0x00,0x07,0x01,0x14,0x01,0x21,0x01,0x2A,0x01,0x37,0x01,0x44,0x01,
0x50,0x01,0x5C,0x01,0x6A,0x01,0x74,0x01,0x81,0x01,0x8E,0x01,0x9B,0x01,0xA8,0x01,
0xB5,0x01,0xC2,0x01,0xCF,0x01,0xDC,0x01,0xE9,0x01,0xF6,0x01,0x03,0x02,0x10,0x02,
0x1C,0x02,0x2A,0x02,0x37,0x02,0x42,0x02,0x4F,0x02,0x5C,0x02,0x69,0x02,0x76,0x02,
0x83,0x02,0x90,0x02,0x9D,0x02,0xAA,0x02,0xB7,0x02,0xC4,0x02,0xD1,0x02,0xDE,0x02,
0xEB,0x02,0xF8,0x02,0x05,0x03,0x12,0x03,0x1F,0x03,0x2C,0x03,0x39,0x03,0x46,0x03,
0x53,0x03,0x60,0x03,0x6D,0x03,0x7A,0x03,0x87,0x03,0x94,0x03,0xA1,0x03,0xAE,0x03,
0xBB,0x03,0xC8,0x03,0xD5,0x03,0xE2,0x03,0xEB,0x03,0xF9,0x03,0x02,0x04,0x0F,0x04,
0x1C,0x04,0x29,0x04,0x36,0x04,0x43,0x04,0x50,0x04,0x5F,0x04,0x6C,0x04,0x79,0x04,
0x88,0x04,0x95,0x04,0xA2,0x04,0xAF,0x04,0xBC,0x04,0xC9,0x04,0xD8,0x04,0xE7,0x04,
0xF4,0x04,0x01,0x05,0x0E,0x05,0x1B,0x05,0x28,0x05,0x35,0x05,0x42,0x05,0x51,0x05,
0x5E,0x05,0x6B,0x05,0x78,0x05,0x85,0x05,0x8D,0x05,0x9A,0x05,0xA7,0x05,0xBB,0x05,
0xD9,0x05,0x00,0x00,0x03,0x00,0x00,0x00,0x07,0x00,0x02,0x00,0x01,0x00,0xC0,0xC0,
0xC0,0xC0,0xC0,0x00,0xC0,0x03,0x00,0x05,0x00,0x01,0x00,0xD8,0xD8,0xD8,0x06,0x00,
0x07,0x00,0x01,0x00,0x00,0x6C,0xFE,0x6C,0xFE,0x6C,0x07,0x00,0x07,0x00,0x01,0x00,
0x10,0x7C,0xD0,0x7C,0x16,0x7C,0x10,0x07,0x00,0x08,0x00,0x01,0x00,0xC3,0xC6,0x0C,
0x18,0x30,0x63,0xC3,0x07,0x00,0x08,0x00,0x01,0x00,0x38,0x6C,0x38,0x7A,0xCC,0xCE,
0x7B,0x03,0x00,0x03,0x00,0x01,0x00,0x60,0x60,0xC0,0x07,0x00,0x04,0x00,0x01,0x00,
0x30,0x60,0xC0,0xC0,0xC0,0x60,0x30,0x07,0x00,0x04,0x00,0x01,0x00,0xC0,0x60,0x30,
0x30,0x30,0x60,0xC0,0x06,0x00,0x07,0x00,0x01,0x00,0x00,0x6C,0x38,0xFE,0x38,0x6C,
0x06,0x00,0x06,0x00,0x01,0x00,0x00,0x30,0x30,0xFC,0x30,0x30,0x08,0x00,0x03,0x00,
0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x60,0x60,0xC0,0x04,0x00,0x04,0x00,0x01,0x00,
0x00,0x00,0x00,0xF0,0x07,0x00,0x02,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0xC0,
0xC0,0x07,0x00,0x08,0x00,0x01,0x00,0x03,0x06,0x0C,0x18,0x30,0x60,0xC0,0x07,0x00,
0x06,0x00,0x01,0x00,0x78,0xCC,0xCC,0xCC,0xCC,0xCC,0x78,0x07,0x00,0x06,0x00,0x01,
0x00,0x30,0x70,0xF0,0x30,0x30,0x30,0xFC,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,
0x0C,0x18,0x30,0x60,0xFC,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0x0C,0x18,0x0C,
0xCC,0x78,0x07,0x00,0x07,0x00,0x01,0x00,0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x0C,0x07,
0x00,0x06,0x00,0x01,0x00,0xF8,0xC0,0xC0,0xF8,0x0C,0x0C,0xF8,0x07,0x00,0x06,0x00,
0x01,0x00,0x78,0xC0,0xC0,0xF8,0xCC,0xCC,0x78,0x07,0x00,0x06,0x00,0x01,0x00,0xFC,
0x0C,0x18,0x30,0x30,0x30,0x30,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xCC,0x78,
0xCC,0xCC,0x78,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xCC,0x7C,0x0C,0xCC,0x78,
0x06,0x00,0x02,0x00,0x01,0x00,0x00,0xC0,0xC0,0x00,0xC0,0xC0,0x08,0x00,0x03,0x00,
0x01,0x00,0x00,0x60,0x60,0x00,0x00,0x60,0x60,0xC0,0x07,0x00,0x05,0x00,0x01,0x00,
0x18,0x30,0x60,0xC0,0x60,0x30,0x18,0x05,0x00,0x04,0x00,0x01,0x00,0x00,0x00,0xF0,
0x00,0xF0,0x07,0x00,0x05,0x00,0x01,0x00,0xC0,0x60,0x30,0x18,0x30,0x60,0xC0,0x07,
0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0x0C,0x18,0x30,0x00,0x30,0x07,0x00,0x06,0x00,
0x01,0x00,0x78,0xCC,0xDC,0xDC,0xD8,0xC0,0x78,0x07,0x00,0x06,0x00,0x01,0x00,0x78,
0xCC,0xCC,0xFC,0xCC,0xCC,0xCC,0x07,0x00,0x06,0x00,0x01,0x00,0xF8,0xCC,0xCC,0xF8,
0xCC,0xCC,0xF8,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xC0,0xC0,0xC0,0xCC,0x78,
0x07,0x00,0x06,0x00,0x01,0x00,0xF8,0xCC,0xCC,0xCC,0xCC,0xCC,0xF8,0x07,0x00,0x05,
0x00,0x01,0x00,0xF8,0xC0,0xC0,0xF0,0xC0,0xC0,0xF8,0x07,0x00,0x05,0x00,0x01,0x00,
0xF8,0xC0,0xC0,0xF0,0xC0,0xC0,0xC0,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xC0,
0xDC,0xCC,0xCC,0x78,0x07,0x00,0x06,0x00,0x01,0x00,0xCC,0xCC,0xCC,0xFC,0xCC,0xCC,
0xCC,0x07,0x00,0x04,0x00,0x01,0x00,0xF0,0x60,0x60,0x60,0x60,0x60,0xF0,0x07,0x00,
0x06,0x00,0x01,0x00,0x0C,0x0C,0x0C,0x0C,0x0C,0xCC,0x78,0x07,0x00,0x07,0x00,0x01,
0x00,0xC6,0xCC,0xD8,0xF0,0xD8,0xCC,0xC6,0x07,0x00,0x05,0x00,0x01,0x00,0xC0,0xC0,
0xC0,0xC0,0xC0,0xC0,0xF8,0x07,0x00,0x08,0x00,0x01,0x00,0xC3,0xE7,0xFF,0xDB,0xC3,
0xC3,0xC3,0x07,0x00,0x06,0x00,0x01,0x00,0xCC,0xCC,0xEC,0xFC,0xDC,0xCC,0xCC,0x07,
0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xCC,0xCC,0xCC,0xCC,0x78,0x07,0x00,0x06,0x00,
0x01,0x00,0xF8,0xCC,0xCC,0xF8,0xC0,0xC0,0xC0,0x07,0x00,0x06,0x00,0x01,0x00,0x78,
0xCC,0xCC,0xCC,0xCC,0xD8,0x6C,0x07,0x00,0x06,0x00,0x01,0x00,0xF8,0xCC,0xCC,0xF8,
0xD8,0xCC,0xCC,0x07,0x00,0x06,0x00,0x01,0x00,0x78,0xCC,0xC0,0x78,0x0C,0xCC,0x78,
0x07,0x00,0x06,0x00,0x01,0x00,0xFC,0x30,0x30,0x30,0x30,0x30,0x30,0x07,0x00,0x06,
0x00,0x01,0x00,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0x7C,0x07,0x00,0x06,0x00,0x01,0x00,
0xCC,0xCC,0xCC,0xCC,0xCC,0x78,0x30,0x07,0x00,0x08,0x00,0x01,0x00,0xC3,0xC3,0xC3,
0xDB,0xFF,0xE7,0xC3,0x07,0x00,0x06,0x00,0x01,0x00,0xCC,0xCC,0x78,0x30,0x78,0xCC,
0xCC,0x07,0x00,0x06,0x00,0x01,0x00,0xCC,0xCC,0xCC,0x78,0x30,0x30,0x30,0x07,0x00,
0x08,0x00,0x01,0x00,0xFF,0x06,0x0C,0x18,0x30,0x60,0xFF,0x07,0x00,0x04,0x00,0x01,
0x00,0xF0,0xC0,0xC0,0xC0,0xC0,0xC0,0xF0,0x07,0x00,0x08,0x00,0x01,0x00,0xC0,0x60,
0x30,0x18,0x0C,0x06,0x03,0x07,0x00,0x04,0x00,0x01,0x00,0xF0,0x30,0x30,0x30,0x30,
0x30,0xF0,0x03,0x00,0x06,0x00,0x01,0x00,0x30,0x78,0xCC,0x08,0x00,0x06,0x00,0x01,
0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFC,0x03,0x00,0x04,0x00,0x01,0x00,0xC0,
0x60,0x30,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0x78,0x0C,0x7C,0xCC,0x7C,0x07,
0x00,0x06,0x00,0x01,0x00,0xC0,0xC0,0xF8,0xCC,0xCC,0xCC,0xF8,0x07,0x00,0x06,0x00,
0x01,0x00,0x00,0x00,0x78,0xCC,0xC0,0xCC,0x78,0x07,0x00,0x06,0x00,0x01,0x00,0x0C,
0x0C,0x7C,0xCC,0xCC,0xCC,0x7C,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0x78,0xCC,
0xFC,0xC0,0x7C,0x07,0x00,0x05,0x00,0x01,0x00,0x38,0x60,0xF8,0x60,0x60,0x60,0x60,
0x09,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0x78,0xCC,0xCC,0xCC,0x7C,0x0C,0x78,0x07,
0x00,0x06,0x00,0x01,0x00,0xC0,0xC0,0xF8,0xCC,0xCC,0xCC,0xCC,0x07,0x00,0x02,0x00,
0x01,0x00,0xC0,0x00,0xC0,0xC0,0xC0,0xC0,0xC0,0x09,0x00,0x04,0x00,0x01,0x00,0x30,
0x00,0x30,0x30,0x30,0x30,0x30,0x30,0xE0,0x07,0x00,0x06,0x00,0x01,0x00,0xC0,0xC0,
0xCC,0xD8,0xF0,0xD8,0xCC,0x07,0x00,0x02,0x00,0x01,0x00,0xC0,0xC0,0xC0,0xC0,0xC0,
0xC0,0xC0,0x07,0x00,0x08,0x00,0x01,0x00,0x00,0x00,0xFE,0xDB,0xDB,0xDB,0xDB,0x07,
0x00,0x06,0x00,0x01,0x00,0x00,0x00,0xF8,0xCC,0xCC,0xCC,0xCC,0x07,0x00,0x06,0x00,
0x01,0x00,0x00,0x00,0x78,0xCC,0xCC,0xCC,0x78,0x09,0x00,0x06,0x00,0x01,0x00,0x00,
0x00,0xF8,0xCC,0xCC,0xCC,0xF8,0xC0,0xC0,0x09,0x00,0x06,0x00,0x01,0x00,0x00,0x00,
0x78,0xCC,0xCC,0xCC,0x7C,0x0C,0x0C,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0x78,
0xCC,0xC0,0xC0,0xC0,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0x78,0xC0,0x78,0x0C,
0xF8,0x07,0x00,0x05,0x00,0x01,0x00,0x60,0x60,0xF8,0x60,0x60,0x60,0x38,0x07,0x00,
0x06,0x00,0x01,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0x7C,0x07,0x00,0x06,0x00,0x01,
0x00,0x00,0x00,0xCC,0xCC,0xCC,0x78,0x30,0x07,0x00,0x08,0x00,0x01,0x00,0x00,0x00,
0xC3,0xC3,0xDB,0xFF,0x66,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0xCC,0x78,0x30,
0x78,0xCC,0x09,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,
0x78,0x07,0x00,0x06,0x00,0x01,0x00,0x00,0x00,0xFC,0x18,0x30,0x60,0xFC,0x07,0x00,
0x04,0x00,0x01,0x00,0x30,0x60,0x60,0xC0,0x60,0x60,0x30,0x07,0x00,0x02,0x00,0x01,
0x00,0xC0,0xC0,0xC0,0x00,0xC0,0xC0,0xC0,0x07,0x00,0x04,0x00,0x01,0x00,0xC0,0x60,
0x60,0x30,0x60,0x60,0xC0,0x02,0x00,0x07,0x00,0x01,0x00,0x76,0xDC,0x07,0x00,0x07,
0x00,0x01,0x00,0x00,0x00,0x70,0xC4,0xCC,0x8C,0x38,0x07,0x00,0x07,0x00,0x01,0x00,
0x00,0x06,0x0C,0xD8,0xF0,0xE0,0xC0,0x08,0x00,0x10,0x00,0x02,0x00,0x7F,0xFE,0xCD,
0xC7,0xB5,0xEF,0xB5,0xEF,0x85,0xEF,0xB5,0xEF,0xB4,0x6F,0x08,0x00,0x13,0x00,0x03,
0x00,0x7F,0xFF,0xC0,0xCC,0x46,0xE0,0xB6,0xDA,0xE0,0xBE,0xDA,0xE0,0xBE,0xC6,0xE0,
0xB6,0xDA,0xE0,0xCE,0xDA,0x20,0x7F,0xFF,0xC0,0x08,0x00,0x11,0x00,0x03,0x00,0x7F,
0xFF,0x00,0xC6,0x73,0x80,0xDD,0xAD,0x80,0xCE,0xEF,0x80,0xDF,0x6F,0x80,0xDD,0xAD,
0x80,0xC6,0x73,0x80,0x7F,0xFF,0x00
};

static void load_font_character_offsets(rawfont_type* data) {
	int index;
	int n_chars = data->last_char - data->first_char + 1;
	byte* pos = (byte*) &RAWFONT_OFFSETS(data)[n_chars];
	for (index = 0; index < n_chars; ++index) {
		image_data_type* image_data;
		int image_bytes;
		RAWFONT_OFFSETS(data)[index].value = SDL_SwapLE16(pos - (byte*) data);
		image_data = (image_data_type*) pos;
		image_bytes = SDL_SwapLE16(image_data->height) * calc_stride(image_data);
		pos = IMAGE_DATA(image_data) + image_bytes;
	}
}

font_type load_font_from_data(/*const*/ rawfont_type* data) {
	font_type font;
	int n_chars;
	chtab_type* chtab;
	dat_pal_type dat_pal;
	int chr;
	int index;
	font.first_char = data->first_char;
	font.last_char = data->last_char;
	font.height_above_baseline = SDL_SwapLE16(data->height_above_baseline);
	font.height_below_baseline = SDL_SwapLE16(data->height_below_baseline);
	font.space_between_lines = SDL_SwapLE16(data->space_between_lines);
	font.space_between_chars = SDL_SwapLE16(data->space_between_chars);
	n_chars = font.last_char - font.first_char + 1;
	/* Allow loading a font even if the offsets for each character image were not supplied in the raw data. */
	if (SDL_SwapLE16(RAWFONT_OFFSETS(data)[0].value) == 0) {
		load_font_character_offsets(data);
	}
	chtab = malloc(sizeof(chtab_type) + sizeof(image_type*) * n_chars);
	chtab->images = (image_type**) (chtab + 1);
	/* Make a dummy palette for decode_image(). */
	memset(&dat_pal, 0, sizeof(dat_pal));
	dat_pal.vga[1].r = dat_pal.vga[1].g = dat_pal.vga[1].b = 0x3F; /* white */
	for (index = 0, chr = data->first_char; chr <= data->last_char; ++index, ++chr) {
		image_type* image;
		/*const*/ image_data_type* image_data = (/*const*/ image_data_type*)((/*const*/ byte*)data + SDL_SwapLE16(RAWFONT_OFFSETS(data)[index].value));
		/*image_data->flags=0; */
		if (image_data->height == SDL_SwapLE16(0)) image_data->height = SDL_SwapLE16(1); /* HACK: decode_image() returns NULL if height==0. */
		chtab->images[index] = image = decode_image(image_data, &dat_pal);
		if (SDL_SetColorKey(image, SDL_TRUE, 0) != 0) {
			sdlperror("load_font_from_data: SDL_SetColorKey");
			quit(1);
		}
	}
	font.chtab = chtab;
	return font;
}

/* Small font data (hardcoded), defined in menu.c */
extern byte hc_small_font_data[];

void load_font(void) {
	/* Try to load font from a file. */
	dat_type* dathandle = open_dat("font", 1);
	hc_font.chtab = load_sprites_from_file(1000, 1<<1, 0);
	close_dat(dathandle);
	if (hc_font.chtab == NULL) {
		/* Use built-in font. */
		hc_font = load_font_from_data((/*const*/ rawfont_type*)hc_font_data);
	}

#ifdef USE_MENU
	hc_small_font = load_font_from_data((rawfont_type*)hc_small_font_data);
#endif

}

/* seg009:35C5 */
int get_char_width(byte character) {
	font_type* font = textstate.ptr_font;
	int width = 0;
	if (character <= font->last_char && character >= font->first_char) {
		image_type* image = font->chtab->images[character - font->first_char];
		if (image != NULL) {
			width += image->w; /*char_ptrs[character - font->first_char]->width; */
			if (width) width += font->space_between_chars;
		}
	}
	return width;
}

/* seg009:3E99 */
int find_linebreak(const char* text,int length,int break_width,int x_align) {
	int curr_char_pos = 0;
	short last_break_pos = 0; /* in characters */
	short curr_line_width = 0; /* in pixels */
	const char* text_pos = text;
	while (curr_char_pos < length) {
		curr_line_width += get_char_width(*text_pos);
		if (curr_line_width <= break_width) {
			char curr_char;
			++curr_char_pos;
			curr_char = *text_pos;
			text_pos++;
			if (curr_char == '\n') {
				return curr_char_pos;
			}
			if (curr_char == '-' ||
				(x_align <= 0 && (curr_char == ' ' || *text_pos == ' ')) ||
				(*text_pos == ' ' && curr_char == ' ')
			) {
				/* May break here. */
				last_break_pos = curr_char_pos;
			}
		} else {
			if (last_break_pos == 0) {
				/* If the first word is wider than break_width then break it. */
				return curr_char_pos;
			} else {
				/* Otherwise break at the last space. */
				return last_break_pos;
			}
		}
	}
	return curr_char_pos;
}

/* seg009:403F */
int get_line_width(const char* text,int length) {
	int width = 0;
	const char* text_pos = text;
	while (--length >= 0) {
		width += get_char_width(*text_pos);
		text_pos++;
	}
	return width;
}

/* seg009:3706 */
int draw_text_character(byte character) {
	/*printf("going to do draw_text_character...\n"); */
	font_type* font = textstate.ptr_font;
	int width = 0;
	if (character <= font->last_char && character >= font->first_char) {
		image_type* image = font->chtab->images[character - font->first_char]; /*char_ptrs[character - font->first_char]; */
		if (image != NULL) {
			method_3_blit_mono(image, textstate.current_x, textstate.current_y - font->height_above_baseline, textstate.textblit, textstate.textcolor);
			width = font->space_between_chars + image->w;
		}
	}
	textstate.current_x += width;
	return width;
}

/* seg009:377F */
int draw_text_line(const char* text,int length) {
	/*hide_cursor(); */
	int width = 0;
	const char* text_pos = text;
	while (--length >= 0) {
		width += draw_text_character(*text_pos);
		text_pos++;
	}
	/*show_cursor(); */
	return width;
}

/* seg009:3755 */
int draw_cstring(const char* string) {
	/*hide_cursor(); */
	int width = 0;
	const char* text_pos = string;
	while ('\0' != *text_pos) {
		width += draw_text_character(*text_pos);
		text_pos++;
	}
	/*show_cursor(); */
	return width;
}

#define MAX_LINES 100

/* seg009:3F01 */
const rect_type* draw_text(const rect_type* rect_ptr,int x_align,int y_align,const char* text,int length) {
	int rem_length;
	const char* line_start;
	const char* line_starts[MAX_LINES];
	int line_lengths[MAX_LINES];
	font_type* font;
	int text_height;
	int text_top;
	int i;
	/*printf("going to do draw_text()...\n"); */
	short rect_top;
	short rect_height;
	short rect_width;
	/*textinfo_type var_C; */
	short num_lines;
	short font_line_distance;
	/*hide_cursor(); */
	/*get_textinfo(&var_C); */
	set_clip_rect(rect_ptr);
	rect_width = rect_ptr->right - rect_ptr->left;
	rect_top = rect_ptr->top;
	rect_height = rect_ptr->bottom - rect_ptr->top;
	num_lines = 0;
	rem_length = length;
	line_start = text;
	do {
		int line_length = find_linebreak(line_start, rem_length, rect_width, x_align);
		if (line_length == 0) break;
		if (num_lines >= MAX_LINES) {
			/*... ERROR! */
			quit(1);
		}
		line_starts[num_lines] = line_start;
		line_lengths[num_lines] = line_length;
		++num_lines;
		line_start += line_length;
		rem_length -= line_length;
	} while(rem_length);
	font = textstate.ptr_font;
	font_line_distance = font->height_above_baseline + font->height_below_baseline + font->space_between_lines;
	text_height = font_line_distance * num_lines - font->space_between_lines;
	text_top = rect_top;
	if (y_align >= 0) {
		if (y_align <= 0) {
			/* middle */
			/* The +1 is for simulating SHR + ADC/SBB. */
			text_top += (rect_height+1)/2 - (text_height+1)/2;
		} else {
			/* bottom */
			text_top += rect_height - text_height;
		}
	}
	textstate.current_y = text_top + font->height_above_baseline;
	for (i = 0; i < num_lines; ++i) {
		int line_width;
		int text_left;
		const char* line_pos = line_starts[i];
		int line_length = line_lengths[i];
		if (x_align < 0 &&
			*line_pos == ' ' &&
			i != 0 &&
			*(line_pos-1) != '\n'
		) {
			/* Skip over space if it's not at the beginning of a line. */
			++line_pos;
			--line_length;
			if (line_length != 0 &&
				*line_pos == ' ' &&
				*(line_pos-2) == '.'
			) {
				/* Skip over second space after point. */
				++line_pos;
				--line_length;
			}
		}
		line_width = get_line_width(line_pos,line_length);
		text_left = rect_ptr->left;
		if (x_align >= 0) {
			if (x_align <= 0) {
				/* center */
				text_left += rect_width/2 - line_width/2;
			} else {
				/* right */
				text_left += rect_width - line_width;
			}
		}
		textstate.current_x = text_left;
		/*printf("going to draw text line...\n"); */
		draw_text_line(line_pos,line_length);
		textstate.current_y += font_line_distance;
	}
	reset_clip_rect();
	/*set_textinfo(...); */
	/*show_cursor(); */
	return rect_ptr;
}

/* seg009:3E4F */
void show_text(const rect_type* rect_ptr,int x_align,int y_align,const char* text) {
	/* stub */
	/*printf("show_text: %s\n",text); */
	draw_text(rect_ptr, x_align, y_align, text, (int)strlen(text));
}

/* seg009:04FF */
void show_text_with_color(const rect_type* rect_ptr,int x_align,int y_align, const char* text,int color) {
	short saved_textcolor;
	saved_textcolor = textstate.textcolor;
	textstate.textcolor = color;
	show_text(rect_ptr, x_align, y_align, text);
	textstate.textcolor = saved_textcolor;
}

/* seg009:3A91 */
void set_curr_pos(int xpos,int ypos) {
	textstate.current_x = xpos;
	textstate.current_y = ypos;
}

/* seg009:145A */
void init_copyprot_dialog() {
	copyprot_dialog = make_dialog_info(&dialog_settings, &dialog_rect_1, &dialog_rect_1, NULL);
	copyprot_dialog->peel = read_peel_from_screen(&copyprot_dialog->peel_rect);
}

/* seg009:0838 */
int showmessage(char *text) {
	word key;
	rect_type rect;
	/*font_type* saved_font_ptr; */
	/*surface_type* old_target; */
	/*old_target = current_target_surface; */
	/*current_target_surface = onscreen_surface_; */
	/* In the disassembly there is some messing with the current_target_surface and font (?) */
	/* However, this does not seem to be strictly necessary */
	if (NULL == offscreen_surface) offscreen_surface = make_offscreen_buffer(&screen_rect); /* In case we get an error before there is an offsceen buffer */
	method_1_blit_rect(offscreen_surface, onscreen_surface_, &copyprot_dialog->peel_rect, &copyprot_dialog->peel_rect, 0);
	draw_dialog_frame(copyprot_dialog);
	/*saved_font_ptr = textstate.ptr_font; */
	/*saved_font_ptr = current_target_surface->ptr_font; */
	/*current_target_surface->ptr_font = ptr_font; */
	shrink2_rect(&rect, &copyprot_dialog->text_rect, 2, 1);
	show_text_with_color(&rect, halign_center, valign_middle, text, color_15_brightwhite);
	/*textstate.ptr_font = saved_font_ptr; */
	/*current_target_surface->ptr_font = saved_font_ptr; */
	clear_kbd_buf();
	do {
		idle();
		key = key_test_quit(); /* Press any key to continue... */
	} while(key == 0);
	/*restore_dialog_peel_2(copyprot_dialog->peel); */
	/*current_target_surface = old_target; */
	need_full_redraw = 1; /* lazy: instead of neatly restoring only the relevant part, just redraw the whole screen */
	return key;
}

/* seg009:08FB */
dialog_type* make_dialog_info(dialog_settings_type* settings, rect_type* dialog_rect,
                                            rect_type* text_rect, peel_type* dialog_peel) {
	dialog_type* dialog_info;
	dialog_info = malloc(sizeof(dialog_type));
	dialog_info->settings = settings;
	dialog_info->has_peel = 0;
	dialog_info->peel = dialog_peel;
	if (text_rect != NULL)
		dialog_info->text_rect = *text_rect;
	calc_dialog_peel_rect(dialog_info);
	if (text_rect != NULL) {        /* does not seem to be quite right; see seg009:0948 (?) */
		read_dialog_peel(dialog_info);
	}
	return dialog_info;
}

/* seg009:0BE7 */
void calc_dialog_peel_rect(dialog_type* dialog) {
	dialog_settings_type* settings;
	settings = dialog->settings;
	dialog->peel_rect.left = dialog->text_rect.left - settings->left_border;
	dialog->peel_rect.top = dialog->text_rect.top - settings->top_border;
	dialog->peel_rect.right = dialog->text_rect.right + settings->right_border + settings->shadow_right;
	dialog->peel_rect.bottom = dialog->text_rect.bottom + settings->bottom_border + settings->shadow_bottom;
}

/* seg009:0BB0 */
void read_dialog_peel(dialog_type* dialog) {
	if (dialog->has_peel) {
		if (dialog->peel == NULL) {
			dialog->peel = read_peel_from_screen(&dialog->peel_rect);
		}
		dialog->has_peel = 1;
		draw_dialog_frame(dialog);
	}
}

/* seg009:09DE */
void draw_dialog_frame(dialog_type* dialog) {
	dialog->settings->method_2_frame(dialog);
}

/* A pointer to this function is the first field of dialog_settings (data:2944) */
/* Perhaps used when replacing a dialog's text with another text (?) */
/* seg009:096F */
void add_dialog_rect(dialog_type* dialog) {
	draw_rect(&dialog->text_rect, color_0_black);
}

/* seg009:09F0 */
void dialog_method_2_frame(dialog_type* dialog) {
	rect_type rect;
	short shadow_right = dialog->settings->shadow_right;
	short shadow_bottom = dialog->settings->shadow_bottom;
	short bottom_border = dialog->settings->bottom_border;
	short outer_border = dialog->settings->outer_border;
	short peel_top = dialog->peel_rect.top;
	short peel_left = dialog->peel_rect.left;
	short peel_bottom = dialog->peel_rect.bottom;
	short peel_right = dialog->peel_rect.right;
	short text_top = dialog->text_rect.top;
	short text_left = dialog->text_rect.left;
	short text_bottom = dialog->text_rect.bottom;
	short text_right = dialog->text_rect.right;
	/* Draw outer border */
	rect.top = peel_top;
	rect.left = peel_left;
	rect.bottom = peel_bottom - shadow_bottom;
	rect.right = peel_right - shadow_right;
	draw_rect(&rect, color_0_black);
	/* Draw shadow (right) */
	rect.top = text_top;
	rect.left = peel_right - shadow_right;
	rect.bottom = peel_bottom;
	rect.right = peel_right;
	draw_rect(&rect, get_text_color(0, color_8_darkgray /*dialog's shadow*/, 0));
	/* Draw shadow (bottom) */
	rect.top = peel_bottom - shadow_bottom;
	rect.left = text_left;
	rect.bottom = peel_bottom;
	rect.right = peel_right;
	draw_rect(&rect, get_text_color(0, color_8_darkgray /*dialog's shadow*/, 0));
	/* Draw inner border (left) */
	rect.top = peel_top + outer_border;
	rect.left = peel_left + outer_border;
	rect.bottom = text_bottom;
	rect.right = text_left;
	draw_rect(&rect, color_15_brightwhite);
	/* Draw inner border (top) */
	rect.top = peel_top + outer_border;
	rect.left = text_left;
	rect.bottom = text_top;
	rect.right = text_right + dialog->settings->right_border - outer_border;
	draw_rect(&rect, color_15_brightwhite);
	/* Draw inner border (right) */
	rect.top = text_top;
	rect.left =  text_right;
	rect.bottom = text_bottom + bottom_border - outer_border;           /* (rect.right stays the same) */
	draw_rect(&rect, color_15_brightwhite);
	/* Draw inner border (bottom) */
	rect.top = text_bottom;
	rect.left = peel_left + outer_border;
	rect.bottom = text_bottom + bottom_border - outer_border;
	rect.right = text_right;
	draw_rect(&rect, color_15_brightwhite);
}

/* seg009:0C44 */
void show_dialog(const char* text) {
	char string[256];
	cstring_write_fmt(string, sizeof(string), 0, "%s\n\nPress any key to continue.\\0", text);
	showmessage(string);
}

/* seg009:0791 */
int get_text_center_y(const rect_type* rect) {
	const font_type* font;
	short empty_height; /* height of empty space above+below the line of text */
	font = &hc_font;/*current_target_surface->ptr_font; */
	empty_height = rect->bottom - font->height_above_baseline - font->height_below_baseline - rect->top;
	return ((empty_height - empty_height % 2) >> 1) + font->height_above_baseline + empty_height % 2 + rect->top;
}

/* seg009:3E77 */
int get_cstring_width(const char* text) {
	int width = 0;
	const char* text_pos = text;
	char curr_char;
	while ('\0' != (curr_char = *text_pos)) {
		text_pos++;
		width += get_char_width(curr_char);
	}
	return width;
}

/* seg009:0767 */
void draw_text_cursor(int xpos,int ypos,int color) {
	set_curr_pos(xpos, ypos);
	/*current_target_surface->*/textstate.textcolor = color;
	draw_text_character('_');
	/*restore_curr_color(); */
	textstate.textcolor = 15;
}

/* seg009:053C */
int input_str(const rect_type* rect,char* buffer,int max_length,const char *initial,int has_initial,int arg_4,int color,int bgcolor) {
	word key;
	short current_xpos;
	short length;
	short cursor_visible;
	short init_length;
	short ypos;
	/* Display the screen keyboard if supported. */
	/*SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1"); */
	SDL_Rect sdlrect;
	rect_to_sdlrect(rect, &sdlrect);
	SDL_SetTextInputRect(&sdlrect);
	SDL_StartTextInput();

	length = 0;
	cursor_visible = 0;
	draw_rect(rect, bgcolor);
	init_length = strlen(initial);
	if (has_initial) {
		strcpy(buffer, initial);
		length = init_length;
	}
	current_xpos = rect->left + arg_4;
	ypos = get_text_center_y(rect);
	set_curr_pos(current_xpos, ypos);
	/*current_target_surface->*/textstate.textcolor = color;
	draw_cstring(initial);
	/*restore_curr_pos?(); */
	current_xpos += get_cstring_width(initial) + (init_length != 0) * arg_4;
	do {
		char entered_char;
		key = 0;
		do {
			if (cursor_visible) {
				draw_text_cursor(current_xpos, ypos, color);
			} else {
				draw_text_cursor(current_xpos, ypos, bgcolor);
			}
			cursor_visible = !cursor_visible;
			start_timer(timer_0, 6);
			if (key) {
				if (cursor_visible) {
					draw_text_cursor(current_xpos, ypos, color);
					cursor_visible = !cursor_visible;
				}
				if (key == SDL_SCANCODE_RETURN) { /* Enter */
					buffer[length] = 0;
					SDL_StopTextInput();
					return length;
				} else break;
			}
			while (!has_timer_stopped(timer_0) && (key = key_test_quit()) == 0) idle();
		} while (1);
		/* Only use the printable ASCII chars (UTF-8 encoding) */
		entered_char = last_text_input <= 0x7E ? last_text_input : 0;
		clear_kbd_buf();

		if (key == SDL_SCANCODE_ESCAPE) { /* Esc */
			draw_rect(rect, bgcolor);
			buffer[0] = 0;
			SDL_StopTextInput();
			return -1;
		}
		if (length != 0 && (key == SDL_SCANCODE_BACKSPACE ||
				key == SDL_SCANCODE_DELETE)) { /* Backspace, Delete */
			--length;
			draw_text_cursor(current_xpos, ypos, bgcolor);
			current_xpos -= get_char_width(buffer[length]);
			set_curr_pos(current_xpos, ypos);
			/*current_target_surface->*/textstate.textcolor = bgcolor;
			draw_text_character(buffer[length]);
			/*restore_curr_pos?(); */
			draw_text_cursor(current_xpos, ypos, color);
		}
		else if (entered_char >= 0x20 && entered_char <= 0x7E && length < max_length) {
			/* Would the new character make the cursor go past the right side of the rect? */
			if (get_char_width('_') + get_char_width(entered_char) + current_xpos < rect->right) {
				draw_text_cursor(current_xpos, ypos, bgcolor);
				set_curr_pos(current_xpos, ypos);
				/*current_target_surface->*/textstate.textcolor = color;
				buffer[length] = entered_char;
				length++;
				current_xpos += draw_text_character(entered_char);
			}
		}
	} while(1);
}

#else /* USE_TEXT */

/* seg009:3706 */
int draw_text_character(byte character) {
	/* stub */
	return 0;
}

/* seg009:3E4F */
void show_text(const rect_type* rect_ptr,int x_align,int y_align,const char *text) {
	/* stub */
}

/* seg009:04FF */
void show_text_with_color(const rect_type* rect_ptr,int x_align,int y_align,const char* text,int color) {
	/*short saved_textcolor; */
	/*saved_textcolor = textstate.textcolor; */
	/*textstate.textcolor = color; */
	show_text(rect_ptr, x_align, y_align, text);
	/*textstate.textcolor = saved_textcolor; */
}

/* seg009:3A91 */
void set_curr_pos(int xpos,int ypos) {
	/* stub */
}

/* seg009:0C44 */
void show_dialog(const char *text) {
	/* stub */
	puts(text);
}

/* seg009:053C */
int input_str(const rect_type* rect,char* buffer,int max_length,const char* initial,int has_initial,int arg_4,int color,int bgcolor) {
	/* stub */
	strncpy(buffer, "dummy input text", max_length);
	return strlen(buffer);
}

int showmessage(char *text) {
	/* stub */
	puts(text);
	return 0;
}

void init_copyprot_dialog() {
	/* stub */
}

void draw_dialog_frame(dialog_type *dialog) {
	/* stub */
}

void add_dialog_rect(dialog_type *dialog) {
	/* stub */
}

void dialog_method_2_frame(dialog_type *dialog) {
	/* stub */
}

#endif /* USE_TEXT */

/* seg009:37E8 */
void draw_rect(const rect_type* rect,int color) {
	method_5_rect(rect, blitters_0_no_transp, color);
}

/* seg009:3985 */
surface_type *rect_sthg(surface_type* surface,const rect_type* rect) {
	/* stub */
	return surface;
}

/* seg009:39CE */
rect_type *shrink2_rect(rect_type* target_rect,const rect_type* source_rect,int delta_x,int delta_y) {
	target_rect->top    = source_rect->top    + delta_y;
	target_rect->left   = source_rect->left   + delta_x;
	target_rect->bottom = source_rect->bottom - delta_y;
	target_rect->right  = source_rect->right  - delta_x;
	return target_rect;
}

/* seg009:3BBA */
void restore_peel(peel_type* peel_ptr) {
	/*printf("restoring peel at (x=%d, y=%d)\n", peel_ptr.rect.left, peel_ptr.rect.top); // debug */
	method_6_blit_img_to_scr(peel_ptr->peel, peel_ptr->rect.left, peel_ptr->rect.top, /*0x10*/0);
	free_peel(peel_ptr);
	/*SDL_FreeSurface(peel_ptr.peel); */
}

/* seg009:3BE9 */
peel_type* read_peel_from_screen(const rect_type* rect) {
	rect_type target_rect;
	/* stub */
	peel_type* result = calloc(1, sizeof(peel_type));
	SDL_Surface* peel_surface;
	/*memset(&result, 0, sizeof(result)); */
	result->rect = *rect;
#ifndef USE_ALPHA
	peel_surface = SDL_CreateRGBSurface(0, rect->right - rect->left, rect->bottom - rect->top,
	                                    24, Rmsk, Gmsk, Bmsk, 0);
#else
	peel_surface = SDL_CreateRGBSurface(0, rect->right - rect->left, rect->bottom - rect->top, 32, Rmsk, Gmsk, Bmsk, Amsk);
#endif
	if (peel_surface == NULL) {
		sdlperror("read_peel_from_screen: SDL_CreateRGBSurface");
		quit(1);
	}
	result->peel = peel_surface;
	target_rect.top = 0;
	target_rect.left = 0;
	target_rect.bottom = rect->right - rect->left;
	target_rect.right = rect->bottom - rect->top;
	method_1_blit_rect(result->peel, current_target_surface, &target_rect, rect, 0);
	return result;
}

/* seg009:3D95 */
int intersect_rect(rect_type* output,const rect_type* input1,const rect_type* input2) {
	short left = MAX(input1->left, input2->left);
	short right = MIN(input1->right, input2->right);
	if (left < right) {
		short top;
		short bottom;
		output->left = left;
		output->right = right;
		top = MAX(input1->top, input2->top);
		bottom = MIN(input1->bottom, input2->bottom);
		if (top < bottom) {
			output->top = top;
			output->bottom = bottom;
			return 1;
		}
	}
	memset(output, 0, sizeof(rect_type));
	return 0;
}

/* seg009:4063 */
rect_type* union_rect(rect_type* output,const rect_type* input1,const rect_type* input2) {
	short top = MIN(input1->top, input2->top);
	short left = MIN(input1->left, input2->left);
	short bottom = MAX(input1->bottom, input2->bottom);
	short right = MAX(input1->right, input2->right);
	output->top = top;
	output->left = left;
	output->bottom = bottom;
	output->right = right;
	return output;
}

enum userevents {
	userevent_SOUND,
	userevent_TIMER
};

short speaker_playing = 0;
short digi_playing = 0;
short midi_playing = 0;

/* The currently playing sound buffer for the PC speaker. */
speaker_type* current_speaker_sound;
/* Index for which note is currently playing. */
int speaker_note_index;
/* Tracks how long the last (partially played) speaker note has been playing (for the audio callback). */
int current_speaker_note_samples_already_emitted;

void speaker_sound_stop(void) {
	if (!speaker_playing) return;
	SDL_LockAudio();
	speaker_playing = 0;
	current_speaker_sound = NULL;
	speaker_note_index = 0;
	current_speaker_note_samples_already_emitted = 0;
	SDL_UnlockAudio();
}

/* The current buffer, holds the resampled sound data. */
byte* digi_buffer = NULL;
/* The current position in digi_buffer. */
byte* digi_remaining_pos = NULL;
/* The remaining length. */
int digi_remaining_length = 0;

/* The properties of the audio device. */
SDL_AudioSpec* digi_audiospec = NULL;
/* The desired samplerate. Everything will be resampled to this. */
const int digi_samplerate = 44100;

void stop_digi(void) {
/*	SDL_PauseAudio(1); */
	if (!digi_playing) return;
	SDL_LockAudio();
	digi_playing = 0;
	/*
//	if (SDL_GetAudioStatus() == SDL_AUDIO_PLAYING) {
		SDL_PauseAudio(1);
		SDL_CloseAudio();
//	}
	if (digi_audiospec != NULL) {
		free(digi_audiospec);
		digi_audiospec = NULL;
	}
	*/
	digi_buffer = NULL;
	digi_remaining_length = 0;
	digi_remaining_pos = NULL;
	SDL_UnlockAudio();
}

/* seg009:7214 */
void stop_sounds() {
	/* stub */
	stop_digi();
	stop_midi();
	speaker_sound_stop();
}

short square_wave_state = 4000; /* If the amplitude is too high, the speaker sounds will be really loud! */
/* fudge: samples are counted in 16.16 fixed point instead of floats */
unsigned int square_wave_samples_since_last_flip;

void generate_square_wave(byte* stream, int note_freq, int samples) {
	int channels = digi_audiospec->channels;
	unsigned int half_period_in_samples = ((unsigned int)digi_audiospec->freq << 15) / note_freq;

	int samples_left = samples;
	while (samples_left > 0) {
		if (square_wave_samples_since_last_flip > half_period_in_samples) {
			/* Produce a square wave by flipping the signal. */
			square_wave_state = ~square_wave_state;
			/* Note(Falcury): not completely sure that this is the right way to prevent glitches in the sound... */
			/* Because I can still hear some hiccups, e.g. in the music. Especially when switching between notes. */
			square_wave_samples_since_last_flip -= half_period_in_samples;
		} else {
			int samples_to_emit;
			int i;
			int samples_until_next_flip = (int)((half_period_in_samples - square_wave_samples_since_last_flip) >> 16);
			++samples_until_next_flip; /* round up. */

			samples_to_emit = MIN(samples_until_next_flip, samples_left);
			for (i = 0; i < samples_to_emit * channels; ++i) {
				*(short*)stream = square_wave_state;
				stream += sizeof(short);
			}
			samples_left -= samples_to_emit;
			square_wave_samples_since_last_flip += samples_to_emit << 16;
		}
	}
}

void speaker_callback(void *userdata, Uint8 *stream, int len) {
	word tempo;
	int total_samples_left;
	int output_channels = digi_audiospec->channels;
	int bytes_per_sample = sizeof(short) * output_channels;
	int samples_requested = len / bytes_per_sample;

	if (current_speaker_sound == NULL) return;
	tempo = SDL_SwapLE16(current_speaker_sound->tempo);

	total_samples_left = samples_requested;
	while (total_samples_left > 0) {
		int note_length_in_samples;
		int note_samples_to_emit;
		size_t copy_len;
		int note_samples_emitted;
		note_type* note = SPEAKER_NOTES(current_speaker_sound) + speaker_note_index;
		if (SDL_SwapLE16(note->frequency) == 0x12 /*end*/) {
			SDL_Event event;
			speaker_playing = 0;
			current_speaker_sound = NULL;
			speaker_note_index = 0;
			memset(&event, 0, sizeof(event));
			event.type = SDL_USEREVENT;
			event.user.code = userevent_SOUND;
			SDL_PushEvent(&event);
			return;
		}

		note_length_in_samples = (note->length * digi_audiospec->freq) / tempo;
		note_samples_to_emit = MIN(note_length_in_samples - current_speaker_note_samples_already_emitted, total_samples_left);
		total_samples_left -= note_samples_to_emit;
		copy_len = (size_t)note_samples_to_emit * bytes_per_sample;
		if (SDL_SwapLE16(note->frequency) <= 0x01 /*rest*/) {
			memset(stream, digi_audiospec->silence, copy_len);
		} else {
			generate_square_wave(stream, SDL_SwapLE16(note->frequency), note_samples_to_emit);
		}
		stream += copy_len;

		note_samples_emitted = current_speaker_note_samples_already_emitted + note_samples_to_emit;
		if (note_samples_emitted < note_length_in_samples) {
			current_speaker_note_samples_already_emitted += note_samples_to_emit;
		} else {
			++speaker_note_index;
			current_speaker_note_samples_already_emitted = 0;
		}
	}
}

/* seg009:7640 */
void play_speaker_sound(sound_buffer_type* buffer) {
	speaker_sound_stop();
	stop_sounds();
	current_speaker_sound = &buffer->u.speaker;
	speaker_note_index = 0;
	speaker_playing = 1;
	SDL_PauseAudio(0);
}

void digi_callback(void *userdata, Uint8 *stream, int len) {
	/* Don't go over the end of either the input or the output buffer. */
	size_t copy_len = MIN(len, digi_remaining_length);
	/*printf("digi_callback(): copy_len = %d\n", copy_len); */
	/*printf("digi_callback(): len = %d\n", len); */
	if (is_sound_on) {
		/* Copy the next part of the input of the output. */
		memcpy(stream, digi_remaining_pos, copy_len);
		/* In case the sound does not fill the buffer: fill the rest of the buffer with silence. */
		memset(stream + copy_len, digi_audiospec->silence, len - copy_len);
	} else {
		/* If sound is off: Mute the sound but keep track of where we are. */
		memset(stream, digi_audiospec->silence, len);
	}
	/* If the sound ended, push an event. */
	if (digi_playing && digi_remaining_length == 0) {
		/*printf("digi_callback(): sound ended\n"); */
		SDL_Event event;
		memset(&event, 0, sizeof(event));
		event.type = SDL_USEREVENT;
		event.user.code = userevent_SOUND;
		digi_playing = 0;
		SDL_PushEvent(&event);
	}
	/* Advance the pointer. */
	digi_remaining_length -= copy_len;
	digi_remaining_pos += copy_len;
}

void audio_callback(void* userdata, Uint8* stream_orig, int len_orig) {

	Uint8* stream;
	int len;
#ifdef USE_FAST_FORWARD
	if (audio_speed > 1) {
		len = len_orig * audio_speed;
		stream = malloc(len);
	} else
#endif
	{
		len = len_orig;
		stream = stream_orig;
	}

	memset(stream, digi_audiospec->silence, len);
	if (digi_playing) {
		digi_callback(userdata, stream, len);
	} else if (speaker_playing) {
		speaker_callback(userdata, stream, len);
	}
	/* Note: music sounds and digi sounds are allowed to play simultaneously (will be blended together) */
	/* I.e., digi sounds and music will not cut each other short. */
	if (midi_playing) {
		midi_callback(userdata, stream, len);
	}

#ifdef USE_FAST_FORWARD
	if (audio_speed > 1) {

#ifdef FAST_FORWARD_MUTE
		memset(stream_orig, digi_audiospec->silence, len_orig);
#else
#ifdef FAST_FORWARD_RESAMPLE_SOUND
		static SDL_AudioCVT cvt;
		static bool cvt_initialized = false;
		if (!cvt_initialized) {
			SDL_BuildAudioCVT(&cvt,
				digi_audiospec->format, digi_audiospec->channels, digi_audiospec->freq * audio_speed,
				digi_audiospec->format, digi_audiospec->channels, digi_audiospec->freq);
			cvt_initialized = true;
		}
		/*realloc(stream, len * cvt.len_mult); */
		/*cvt.buf = stream; */
		cvt.len = len;
		cvt.buf = malloc(cvt.len * cvt.len_mult);
		memcpy(cvt.buf, stream, cvt.len);
		/*printf("cvt.needed = %d\n", cvt.needed); */
		/*printf("cvt.len_mult = %d\n", cvt.len_mult); */
		/*printf("cvt.len_ratio = %lf\n", cvt.len_ratio); */
		SDL_ConvertAudio(&cvt);

		memcpy(stream_orig, cvt.buf, len_orig);
		free(cvt.buf);
		cvt.buf = NULL;
#else
		/* Hack: use the beginning of the buffer instead of resampling. */
		memcpy(stream_orig, stream, len_orig);
#endif
#endif

		free(stream);
	}
#endif

}

int digi_unavailable = 0;
void init_digi() {
	SDL_AudioFormat desired_audioformat;
	SDL_AudioSpec *desired;
	if (digi_unavailable) return;
	if (digi_audiospec != NULL) return;
	/* Open the audio device. Called once. */
	/*printf("init_digi(): called\n"); */

	desired_audioformat = AUDIO_S16SYS;

	desired = (SDL_AudioSpec *)malloc(sizeof(SDL_AudioSpec));
	memset(desired, 0, sizeof(SDL_AudioSpec));
	desired->freq = digi_samplerate; /*buffer->digi.sample_rate; */
	desired->format = desired_audioformat;
	desired->channels = 2;
	desired->samples = 1024;
	desired->callback = audio_callback;
	desired->userdata = NULL;
	if (SDL_OpenAudio(desired, NULL) != 0) {
		sdlperror("init_digi: SDL_OpenAudio");
		/*quit(1); */
		digi_unavailable = 1;
		return;
	}
	/*SDL_PauseAudio(0); */
	digi_audiospec = desired;
}

const int sound_channel = 0;
const int max_sound_id = 58;

/* fudge: the sound names only name OGG music, which is not supported */
void load_sound_names() {
}

char* sound_name(int index) {
	return NULL;
}

sound_buffer_type* convert_digi_sound(sound_buffer_type* digi_buffer);

sound_buffer_type* load_sound(int index) {
	sound_buffer_type* result = NULL;
	/*printf("load_sound(%d)\n", index); */
	init_digi();
	if (result == NULL) {
		/*printf("Trying to load from DAT\n"); */
		result = (sound_buffer_type*) load_from_opendats_alloc(index + 10000, "bin", NULL, NULL);
	}
	if (result != NULL && (result->type & 7) == sound_digi) {
		sound_buffer_type* converted = convert_digi_sound(result);
		free(result);
		result = converted;
	}
	return result;
}

int wave_version = -1;

typedef struct waveinfo_type {
	int sample_rate;
	int sample_size;
	int sample_count;
	byte* samples;
} waveinfo_type;

bool determine_wave_version(sound_buffer_type *buffer, waveinfo_type* waveinfo) {
	int version = wave_version;
	if (version == -1) {
		/* Determine the version of the wave data. */
		version = 0;
		if (buffer->u.digi.sample_size == 8) version += 1;
		if (buffer->u.digi_new.sample_size == 8) version += 2;
		if (version == 1 || version == 2) wave_version = version;
	}

	switch (version) {
		case 1: /* 1.0 and 1.1 */
			waveinfo->sample_rate = SDL_SwapLE16(buffer->u.digi.sample_rate);
			waveinfo->sample_size = buffer->u.digi.sample_size;
			waveinfo->sample_count = SDL_SwapLE16(buffer->u.digi.sample_count);
			waveinfo->samples = DIGI_SAMPLES(&buffer->u.digi);
			return true;
		case 2: /* 1.3 and 1.4 (and PoP2) */
			waveinfo->sample_rate = SDL_SwapLE16(buffer->u.digi_new.sample_rate);
			waveinfo->sample_size = buffer->u.digi_new.sample_size;
			waveinfo->sample_count = SDL_SwapLE16(buffer->u.digi_new.sample_count);
			waveinfo->samples = DIGI_SAMPLES(&buffer->u.digi_new);
			return true;
		case 3: /* ambiguous */
			return false;
		default: /* case 0, unknown */
			return false;
	}
}

sound_buffer_type* convert_digi_sound(sound_buffer_type* digi_buffer) {
	waveinfo_type waveinfo;
	unsigned int step;
	unsigned int src_frame_0;
	unsigned int fraction;
	unsigned int source_length;
	int expanded_frames;
	int expanded_length;
	sound_buffer_type* converted_buffer;
	byte* source;
	short* dest;
	int i;
	init_digi();
	if (digi_unavailable) return NULL;
	if (false == determine_wave_version(digi_buffer, &waveinfo)) return NULL;

	/* fudge: the source position steps in 16.16 fixed point instead of floats */
	step = ((unsigned int)waveinfo.sample_rate << 16) / digi_audiospec->freq;
	src_frame_0 = 0;
	fraction = 0;

	source_length = waveinfo.sample_count;
	expanded_frames = source_length * digi_audiospec->freq / waveinfo.sample_rate;
	expanded_length = expanded_frames * 2 * sizeof(short);
	converted_buffer = malloc(sizeof(sound_buffer_type) + expanded_length);

	converted_buffer->type = sound_digi_converted;
	converted_buffer->u.converted.length = expanded_length;

	source = waveinfo.samples;
	/*short* dest = converted_buffer->converted.samples; */
	dest = malloc(converted_buffer->u.converted.length);
        converted_buffer->u.converted.samples = dest;

	for (i = 0; i < expanded_frames; ++i, fraction += step) {
		int sample_0;
		short interpolated_sample;
		int channel;
		src_frame_0 += fraction >> 16;
		fraction &= 0xFFFF;

		sample_0 = (source[src_frame_0] | (source[src_frame_0] << 8)) - 32768;
		if (src_frame_0 >= waveinfo.sample_count-1) {
			interpolated_sample = (short)sample_0;
		} else {
			int src_frame_1 = src_frame_0 + 1;
			int alpha = fraction >> 1;
			int sample_1 = (source[src_frame_1] | (source[src_frame_1] << 8)) - 32768;
			interpolated_sample = (short)((sample_0 * (32768 - alpha) + sample_1 * alpha) >> 15);
		}
		for (channel = 0; channel < digi_audiospec->channels; ++channel) {
			*dest++ = interpolated_sample;
		}
	}

	return converted_buffer;
}

/* seg009:74F0 */
void play_digi_sound(sound_buffer_type* buffer) {
	/*if (!is_sound_on) return; */
	init_digi();
	if (digi_unavailable) return;
	stop_digi();
/*	stop_sounds(); */
	/*printf("play_digi_sound(): called\n"); */
	if ((buffer->type & 7) != sound_digi_converted) {
		return;
	}
	SDL_LockAudio();
	digi_buffer = (byte*) buffer->u.converted.samples;
	digi_playing = 1;
	digi_remaining_length = buffer->u.converted.length;
	digi_remaining_pos = digi_buffer;
	SDL_UnlockAudio();
	SDL_PauseAudio(0);
}

void free_sound(sound_buffer_type* buffer) {
	if (buffer == NULL) return;
	/* fudge: upstream leaks a converted sound's samples, which are allocated apart from it */
	if (buffer->type == sound_digi_converted) {
		free(buffer->u.converted.samples);
	}
	free(buffer);
}

/* seg009:7220 */
void play_sound_from_buffer(sound_buffer_type* buffer) {

#ifdef USE_REPLAY
	if (replaying && skipping_replay) return;
#endif

	/* stub */
	if (buffer == NULL) {
		/*quit(1); */
		return;
	}
	switch (buffer->type & 7) {
		case sound_speaker:
			play_speaker_sound(buffer);
		break;
		case sound_digi_converted:
		case sound_digi:
			play_digi_sound(buffer);
		break;
		case sound_midi:
			play_midi_sound(buffer);
		break;
		case sound_ogg:
		break;
		default:
			quit(1);
		break;
	}
}

void turn_music_on_off(byte new_state) {
	enable_music = new_state;
	turn_sound_on_off(is_sound_on);
}

/* seg009:7273 */
void turn_sound_on_off(byte new_state) {
	/* stub */
	is_sound_on = new_state;
	/*if (!is_sound_on) stop_sounds(); */
}

/* seg009:7299 */
int check_sound_playing() {
	return speaker_playing || digi_playing || midi_playing;
}

/* fudge: the onscreen surface is drawn straight into the framebuffer, scaled by the glue */
void apply_aspect_ratio() {
}

void window_resized() {
}

void init_overlay(void) {
}

void init_scaling(void) {
}

void set_gr_mode(byte grmode) {
	onscreen_surface_ = SDL_CreateRGBSurface(0, 320, 200, 24, Rmsk, Gmsk, Bmsk, 0);
	if (onscreen_surface_ == NULL) {
		quit(1);
	}
	graphics_mode = gmMcgaVga;
#ifdef USE_TEXT
	load_font();
#endif
}

SDL_Surface* get_final_surface() {
	return onscreen_surface_;
}

void draw_overlay(void) {
}

void update_screen() {
	glue_present(onscreen_surface_);
}

void set_pal_arr(int start,int count,const rgb_type* array) {
	int i;
	/* stub */
	for (i = 0; i < count; ++i) {
		if (array) {
			set_pal(start + i, array[i].r, array[i].g, array[i].b);
		} else {
			set_pal(start + i, 0, 0, 0);
		}
	}
}

rgb_type palette[256];

/* seg009:92DF */
void set_pal(int index,int red,int green,int blue) {
	/* stub */
	/*palette[index] = ((red&0x3F)<<2)|((green&0x3F)<<2<<8)|((blue&0x3F)<<2<<16); */
	palette[index].r = red;
	palette[index].g = green;
	palette[index].b = blue;
}

/* seg009:969C */
int add_palette_bits(byte n_colors) {
	/* stub */
	return 0;
}

/* seg009:9C36 */
int find_first_pal_row(int which_rows_mask) {
	word which_row = 0;
	word row_mask = 1;
	do {
		if (row_mask & which_rows_mask) {
			return which_row;
		}
		++which_row;
		row_mask <<= 1;
	} while (which_row < 16);
	return 0;
}

/* seg009:9C6C */
int get_text_color(int cga_color,int low_half,int high_half_mask) {
	if (graphics_mode == gmCga || graphics_mode == gmHgaHerc) {
		return cga_color;
	} else if (graphics_mode == gmMcgaVga && high_half_mask != 0) {
		return (find_first_pal_row(high_half_mask) << 4) + low_half;
	} else {
		return low_half;
	}
}

void load_from_opendats_metadata(int resource_id, const char* extension, FILE** out_fp, data_location* result, byte* checksum, int* size, dat_type** out_pointer) {
	char image_filename[POP_MAX_PATH];
	dat_type *pointer;
	FILE* fp = NULL;
	*result = data_none;
	/* Go through all open DAT files. */
	for (pointer = dat_chain_ptr; fp == NULL && pointer != NULL; pointer = pointer->next_dat) {
		*out_pointer = pointer;
		if (pointer->handle != NULL) {
			dat_table_type* dat_table;
			int i;
			/* If it's an actual DAT file: */
			fp = pointer->handle;
			dat_table = pointer->dat_table;
			for (i = 0; i < SDL_SwapLE16(dat_table->res_count); ++i) {
				if (SDL_SwapLE16(DAT_TABLE_ENTRIES(dat_table)[i].id) == resource_id) {
					break;
				}
			}
			if (i < SDL_SwapLE16(dat_table->res_count)) {
				/* found */
				*result = data_DAT;
				*size = SDL_SwapLE16(DAT_TABLE_ENTRIES(dat_table)[i].size);
				if (strcmp(extension,"png") == 0 && *size <= 2) {
					/* Skip empty images in DATs, so we can fall back to directories. */
					/* This is useful for teleport graphics for example. */
					fp = NULL;
					*result = data_none;
					*size = 0;
				} else
				if (fseek(fp, SDL_SwapLE32(DAT_TABLE_ENTRIES(dat_table)[i].offset), SEEK_SET) ||
				    fread(checksum, 1, 1, fp) != 1
				) {
					fp = NULL;
				}
			} else {
				/* not found */
				fp = NULL;
			}
		}
		/* If the image is not in the DAT then try the directory as well. */
		if (*result == data_none) {
			size_t len;
			/* If it's a directory: */
			char filename_no_ext[POP_MAX_PATH];
			/* strip the .DAT file extension from the filename (use folders simply named TITLE, KID, VPALACE, etc.) */
			strncpy(filename_no_ext, pointer->filename, sizeof(filename_no_ext));
			len = strlen(filename_no_ext);
			if (len >= 5 && filename_no_ext[len-4] == '.') {
				filename_no_ext[len-4] = '\0'; /* terminate, so ".DAT" is deleted from the filename */
			}
			cstring_write_fmt(image_filename, sizeof(image_filename), 0, "data/%s/res%i.%s\\0", filename_no_ext, &resource_id, extension);
			if (!use_custom_levelset) {
				/*printf("loading (binary) %s",image_filename); */
				fp = fopen(locate_file(image_filename), "rb");
			}
			else {
				if (fp == NULL && !skip_normal_data_files) {
					fp = fopen(locate_file(image_filename), "rb");
				}
			}

			if (fp != NULL) {
				*result = data_directory;
				*size = port_filesize(fp);
			}
		}
	}
	*out_fp = fp;
	if (fp == NULL) {
		*result = data_none;
/*		printf(" FAILED\n"); */
		/*return NULL; */
	}
	/*... */
}

/* seg009:9F34 */
void close_dat(dat_type* pointer) {
	dat_type** prev = &dat_chain_ptr;
	dat_type* curr = dat_chain_ptr;
	while (curr != NULL) {
		if (curr == pointer) {
			*prev = curr->next_dat;
			if (curr->handle) fclose(curr->handle);
			if (curr->dat_table) free(curr->dat_table);
			free(curr);
			return;
		}
		curr = curr->next_dat;
		prev = &((*prev)->next_dat);
	}
	/* stub */
}

/* seg009:9F80 */
void *load_from_opendats_alloc(int resource, const char* extension, data_location* out_result, int* out_size) {
	void* area;
	/* stub */
	/*printf("id = %d\n",resource); */
	dat_type* pointer;
	data_location result;
	byte checksum;
	int size;
	FILE* fp = NULL;
	load_from_opendats_metadata(resource, extension, &fp, &result, &checksum, &size, &pointer);
	if (out_result != NULL) *out_result = result;
	if (out_size != NULL) *out_size = size;
	if (result == data_none) return NULL;
	area = malloc(size);
	/*read(fd, area, size); */
	if (fread(area, size, 1, fp) != 1) {
		free(area);
		area = NULL;
	}
	if (result == data_directory) fclose(fp);
	/* XXX: check checksum */
	return area;
}

/* seg009:A172 */
int load_from_opendats_to_area(int resource,void* area,int length, const char* extension) {
	/* stub */
	/*return 0; */
	dat_type* pointer;
	data_location result;
	byte checksum;
	int size;
	FILE* fp = NULL;
	load_from_opendats_metadata(resource, extension, &fp, &result, &checksum, &size, &pointer);
	if (result == data_none) return 0;
	if (fread(area, MIN(size, length), 1, fp) != 1) {
		memset(area, 0, MIN(size, length));
	}
	if (result == data_directory) fclose(fp);
	/* XXX: check checksum */
	return 0;
}

/* SDL-specific implementations */

void rect_to_sdlrect(const rect_type* rect, SDL_Rect* sdlrect) {
	sdlrect->x = rect->left;
	sdlrect->y = rect->top;
	sdlrect->w = rect->right - rect->left;
	sdlrect->h = rect->bottom - rect->top;
}

void method_1_blit_rect(surface_type* target_surface,surface_type* source_surface,const rect_type* target_rect, const rect_type* source_rect,int blit) {
	SDL_Rect src_rect;
	SDL_Rect dest_rect;
	rect_to_sdlrect(source_rect, &src_rect);
	rect_to_sdlrect(target_rect, &dest_rect);

	if (blit == blitters_0_no_transp) {
		/* Disable transparency. */
		if (SDL_SetColorKey(source_surface, 0, 0) != 0) {
			sdlperror("method_1_blit_rect: SDL_SetColorKey");
			quit(1);
		}
	} else {
		/* Enable transparency. */
		if (SDL_SetColorKey(source_surface, SDL_TRUE, 0) != 0) {
			sdlperror("method_1_blit_rect: SDL_SetColorKey");
			quit(1);
		}
	}
	if (SDL_BlitSurface(source_surface, &src_rect, target_surface, &dest_rect) != 0) {
		sdlperror("method_1_blit_rect: SDL_BlitSurface");
		quit(1);
	}
}

image_type* method_3_blit_mono(image_type* image,int xpos,int ypos,int blitter,byte color) {
	SDL_Surface* colored_image;
	rgb_type palette_color;
	uint32_t rgb_color;
	int stride;
	int y;
	SDL_Rect src_rect;
	SDL_Rect dest_rect;
	int w = image->w;
	int h = image->h;
	if (SDL_SetColorKey(image, SDL_TRUE, 0) != 0) {
		sdlperror("method_3_blit_mono: SDL_SetColorKey");
		quit(1);
	}
	colored_image = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ARGB8888, 0);

	SDL_SetSurfaceBlendMode(colored_image, SDL_BLENDMODE_NONE);
	/* Causes problems with SDL 2.0.5 (see #105)
	if (SDL_SetColorKey(colored_image, SDL_TRUE, 0) != 0) {
		sdlperror("method_3_blit_mono: SDL_SetColorKey");
		quit(1);
	}
	*/

	if (SDL_LockSurface(colored_image) != 0) {
		sdlperror("method_3_blit_mono: SDL_LockSurface");
		quit(1);
	}

	palette_color = palette[color];
	rgb_color = SDL_MapRGB(colored_image->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2) & 0xFFFFFF;
	stride = colored_image->pitch;
	for (y = 0; y < h; ++y) {
		int x;
		uint32_t* pixel_ptr = (uint32_t*) ((byte*)colored_image->pixels + stride * y);
		for (x = 0; x < w; ++x) {
			/* set RGB but leave alpha */
			*pixel_ptr = (*pixel_ptr & 0xFF000000) | rgb_color;
			/*printf("pixel x=%d, y=%d, color = 0x%8x\n", x, y, *pixel_ptr); */
			++pixel_ptr;
		}
	}
	SDL_UnlockSurface(colored_image);

	src_rect.x = 0;
	src_rect.y = 0;
	src_rect.w = image->w;
	src_rect.h = image->h;
	dest_rect.x = xpos;
	dest_rect.y = ypos;
	dest_rect.w = image->w;
	dest_rect.h = image->h;

	SDL_SetSurfaceBlendMode(colored_image, SDL_BLENDMODE_BLEND);
	SDL_SetSurfaceBlendMode(current_target_surface, SDL_BLENDMODE_BLEND);
	SDL_SetSurfaceAlphaMod(colored_image, 255);
	if (SDL_BlitSurface(colored_image, &src_rect, current_target_surface, &dest_rect) != 0) {
		sdlperror("method_3_blit_mono: SDL_BlitSurface");
		quit(1);
	}
	SDL_FreeSurface(colored_image);

	return image;
}

/* Workaround for a bug in SDL2 (before v2.0.4): */
/* https://bugzilla.libsdl.org/show_bug.cgi?id=2986 */
/* SDL_FillRect onto a 24-bit surface swaps Red and Blue component */

bool RGB24_bug_checked = false;
bool RGB24_bug_affected;

bool RGB24_bug_check(void) {
	if (!RGB24_bug_checked) {
		/* Check if the bug occurs in this version of SDL. */
		SDL_Surface* test_surface = SDL_CreateRGBSurface(0, 1, 1, 24, 0, 0, 0, 0);
		if (NULL == test_surface) sdlperror("SDL_CreateSurface in RGB24_bug_check");
		/* Fill with red. */
		SDL_FillRect(test_surface, NULL, SDL_MapRGB(test_surface->format, 0xFF, 0, 0));
		if (0 != SDL_LockSurface(test_surface)) sdlperror("SDL_LockSurface in RGB24_bug_check");
		/* Read red component of pixel. */
		RGB24_bug_affected = (*(Uint32*)test_surface->pixels & test_surface->format->Rmask) == 0;
		SDL_UnlockSurface(test_surface);
		SDL_FreeSurface(test_surface);
		RGB24_bug_checked = true;
	}
	return RGB24_bug_affected;
}

int safe_SDL_FillRect(SDL_Surface* dst, const SDL_Rect* rect, Uint32 color) {
	if (dst->format->BitsPerPixel == 24 && RGB24_bug_check()) {
		/* In the buggy version, SDL_FillRect swaps R and B, so we swap it once more. */
		color = ((color & 0xFF) << 16) | (color & 0xFF00) | ((color & 0xFF0000) >> 16);
	}
	return SDL_FillRect(dst, rect, color);
}
/* End of workaround. */

const rect_type* method_5_rect(const rect_type* rect,int blit,byte color) {
	SDL_Rect dest_rect;
	rgb_type palette_color;
	uint32_t rgb_color;
	rect_to_sdlrect(rect, &dest_rect);
	palette_color = palette[color];
#ifndef USE_ALPHA
	rgb_color = SDL_MapRGBA(current_target_surface->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2, 0xFF);
#else
	uint32_t rgb_color = SDL_MapRGBA(current_target_surface->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2, color == 0 ? SDL_ALPHA_TRANSPARENT : SDL_ALPHA_OPAQUE);
#endif
	if (safe_SDL_FillRect(current_target_surface, &dest_rect, rgb_color) != 0) {
		sdlperror("method_5_rect: SDL_FillRect");
		quit(1);
	}
	return rect;
}

void draw_rect_with_alpha(const rect_type* rect, byte color, byte alpha) {
	SDL_Rect dest_rect;
	rgb_type palette_color;
	uint32_t rgb_color;
	rect_to_sdlrect(rect, &dest_rect);
	palette_color = palette[color];
	rgb_color = SDL_MapRGBA(overlay_surface->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2, alpha);
	if (safe_SDL_FillRect(current_target_surface, &dest_rect, rgb_color) != 0) {
		sdlperror("draw_rect_with_alpha: SDL_FillRect");
		quit(1);
	}
}

void draw_rect_contours(const rect_type* rect, byte color) {
	SDL_Rect dest_rect;
	rgb_type palette_color;
	uint32_t rgb_color;
	int bytes_per_pixel;
	int pitch;
	byte* pixels;
	int xmin;
	int xmax;
	int ymin;
	int ymax;
	byte* row;
	uint32_t* pixel;
	int x;
	int y;
	/* TODO: handle 24 bit surfaces? (currently, 32 bit surface is assumed) */
	if (current_target_surface->format->BitsPerPixel != 32) {
		return;
	}
	rect_to_sdlrect(rect, &dest_rect);
	palette_color = palette[color];
	rgb_color = SDL_MapRGBA(overlay_surface->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2, 0xFF);
	if (SDL_LockSurface(current_target_surface) != 0) {
		sdlperror("draw_rect_contours: SDL_LockSurface");
		quit(1);
	}
	bytes_per_pixel = current_target_surface->format->BytesPerPixel;
	pitch = current_target_surface->pitch;
	pixels = current_target_surface->pixels;
	xmin = MIN(dest_rect.x,               current_target_surface->w);
	xmax = MIN(dest_rect.x + dest_rect.w, current_target_surface->w);
	ymin = MIN(dest_rect.y,               current_target_surface->h);
	ymax = MIN(dest_rect.y + dest_rect.h, current_target_surface->h);
	row = pixels + ymin*pitch;
	pixel = (uint32_t*) (row + xmin*bytes_per_pixel);
	for (x = xmin; x < xmax; ++x) {
		*pixel++ = rgb_color;
	}
	for (y = ymin+1; y < ymax-1; ++y) {
		row += pitch;
		*(uint32_t*)(row + xmin*bytes_per_pixel) = rgb_color;
		*(uint32_t*)(row + (xmax-1)*bytes_per_pixel) = rgb_color;
	}
	pixel = (uint32_t*) (pixels + (ymax-1)*pitch + xmin*bytes_per_pixel);
	for (x = xmin; x < xmax; ++x) {
		*pixel++ = rgb_color;
	}

	SDL_UnlockSurface(current_target_surface);
}

void blit_xor(SDL_Surface* target_surface, SDL_Rect* dest_rect, SDL_Surface* image, SDL_Rect* src_rect) {
	SDL_Surface* helper_surface;
	SDL_Surface* image_24;
	SDL_Rect dest_rect2;
	int size;
	byte *p_src;
	byte *p_dest;
	int i;
	if (dest_rect->w != src_rect->w || dest_rect->h != src_rect->h) {
		quit(1);
	}
	helper_surface = SDL_CreateRGBSurface(0, dest_rect->w, dest_rect->h, 24, Rmsk, Gmsk, Bmsk, 0);
	if (helper_surface == NULL) {
		sdlperror("blit_xor: SDL_CreateRGBSurface");
		quit(1);
	}
	image_24 = SDL_ConvertSurface(image, helper_surface->format, 0);
	/*SDL_CreateRGBSurface(0, src_rect->w, src_rect->h, 24, Rmsk, Gmsk, Bmsk, 0); */
	if (image_24 == NULL) {
		sdlperror("blit_xor: SDL_CreateRGBSurface");
		quit(1);
	}
	dest_rect2 = *src_rect;
	/* Read what is currently where we want to draw the new image. */
	if (SDL_BlitSurface(target_surface, dest_rect, helper_surface, &dest_rect2) != 0) {
		sdlperror("blit_xor: SDL_BlitSurface");
		quit(1);
	}
	if (SDL_LockSurface(image_24) != 0) {
		sdlperror("blit_xor: SDL_LockSurface");
		quit(1);
	}
	if (SDL_LockSurface(helper_surface) != 0) {
		sdlperror("blit_xor: SDL_LockSurface");
		quit(1);
	}
	size = helper_surface->h * helper_surface->pitch;
	p_src = (byte*) image_24->pixels;
	p_dest = (byte*) helper_surface->pixels;

	/* Xor the old area with the image. */
	for (i = 0; i < size; ++i) {
		*p_dest ^= *p_src;
		++p_src; ++p_dest;
	}
	SDL_UnlockSurface(image_24);
	SDL_UnlockSurface(helper_surface);
	/* Put the new area in place of the old one. */
	if (SDL_BlitSurface(helper_surface, src_rect, target_surface, dest_rect) != 0) {
		sdlperror("blit_xor: SDL_BlitSurface 2065");
		quit(1);
	}
	SDL_FreeSurface(image_24);
	SDL_FreeSurface(helper_surface);
}

#ifdef USE_COLORED_TORCHES
void draw_colored_torch(int color, SDL_Surface* image, int xpos, int ypos) {
	SDL_Surface* colored_image;
	int w;
	int h;
	int iRed;
	int iGreen;
	int iBlue;
	uint32_t old_color;
	uint32_t new_color;
	int stride;
	int y;
	if (SDL_SetColorKey(image, SDL_TRUE, 0) != 0) {
		sdlperror("draw_colored_torch: SDL_SetColorKey");
		quit(1);
	}

	colored_image = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_SetSurfaceBlendMode(colored_image, SDL_BLENDMODE_NONE);

	if (SDL_LockSurface(colored_image) != 0) {
		sdlperror("draw_colored_torch: SDL_LockSurface");
		quit(1);
	}

	w = colored_image->w;
	h = colored_image->h;
	iRed = ((color >> 4) & 3) * 85;
	iGreen = ((color >> 2) & 3) * 85;
	iBlue = ((color >> 0) & 3) * 85;
	old_color = SDL_MapRGB(colored_image->format, 0xFC, 0x84, 0x00) & 0xFFFFFF; /* the orange in the flame */
	new_color = SDL_MapRGB(colored_image->format, iRed, iGreen, iBlue) & 0xFFFFFF;
	stride = colored_image->pitch;
	for (y = 0; y < h; ++y) {
		int x;
		uint32_t* pixel_ptr = (uint32_t*) ((byte*)colored_image->pixels + stride * y);
		for (x = 0; x < w; ++x) {
			if ((*pixel_ptr & 0xFFFFFF) == old_color) {
				/* set RGB but leave alpha */
				*pixel_ptr = (*pixel_ptr & 0xFF000000) | new_color;
			}
			++pixel_ptr;
		}
	}
	SDL_UnlockSurface(colored_image);

	method_6_blit_img_to_scr(colored_image, xpos, ypos, blitters_0_no_transp);
	SDL_FreeSurface(colored_image);
}
#endif

image_type* method_6_blit_img_to_scr(image_type* image,int xpos,int ypos,int blit) {
	SDL_Rect src_rect;
	SDL_Rect dest_rect;
	if (image == NULL) {
		/*quit(1); */
		return NULL;
	}

	if (blit == blitters_9_black) {
		method_3_blit_mono(image, xpos, ypos, blitters_9_black, 0);
		return image;
	}

	src_rect.x = 0;
	src_rect.y = 0;
	src_rect.w = image->w;
	src_rect.h = image->h;
	dest_rect.x = xpos;
	dest_rect.y = ypos;
	dest_rect.w = image->w;
	dest_rect.h = image->h;

	if (blit == blitters_3_xor) {
		blit_xor(current_target_surface, &dest_rect, image, &src_rect);
		return image;
	}

#ifdef USE_COLORED_TORCHES
	if (blit >= blitters_colored_flame && blit <= blitters_colored_flame_last) {
		draw_colored_torch(blit - blitters_colored_flame, image, xpos, ypos);
		return image;
	}
#endif

	SDL_SetSurfaceBlendMode(image, SDL_BLENDMODE_NONE);
	SDL_SetColorKey(image, SDL_FALSE, 0);
	SDL_SetSurfaceAlphaMod(image, 255);

	/*printf("format = %s\n", SDL_GetPixelFormatName(image->format->format)); */
	/* Fix the background color of teleport images on SDL_image 2.6.2, where they are loaded as RGBA. */
	/* For transparency, paletted images need colorkeying, RGB(A) images need blending. */
	if (blit == blitters_0_no_transp) {
		if (SDL_ISPIXELFORMAT_INDEXED(image->format->format)) {
			SDL_SetColorKey(image, SDL_FALSE, 0);
			/*printf("colorkey = SDL_FALSE\n"); */
		} else {
			SDL_SetSurfaceBlendMode(image, SDL_BLENDMODE_NONE);
			/*printf("SDL_BLENDMODE_NONE\n"); */
		}
	}
	else {
		if (SDL_ISPIXELFORMAT_INDEXED(image->format->format)) {
			SDL_SetColorKey(image, SDL_TRUE, 0);
			/*printf("colorkey = SDL_TRUE\n"); */
		} else {
			SDL_SetSurfaceBlendMode(image, SDL_BLENDMODE_BLEND);
			/*printf("SDL_BLENDMODE_BLEND\n"); */
		}
	}
	if (SDL_BlitSurface(image, &src_rect, current_target_surface, &dest_rect) != 0) {
		sdlperror("method_6_blit_img_to_scr: SDL_BlitSurface 2247");
		/*quit(1); */
	}
/*
	if (SDL_SetSurfaceAlphaMod(image, 0) != 0) {
		sdlperror("method_6_blit_img_to_scr: SDL_SetAlpha");
		quit(1);
	}
*/
	return image;
}

#ifndef USE_COMPAT_TIMER
int fps = BASE_FPS;
Uint32 timer_last_counter[NUM_TIMERS];
#endif
int wait_time[NUM_TIMERS];


#ifdef USE_COMPAT_TIMER
Uint32 timer_callback(Uint32 interval, void *param) {
	SDL_Event event;
	memset(&event, 0, sizeof(event));
	event.type = SDL_USEREVENT;
	event.user.code = userevent_TIMER;
	event.user.data1 = param;
	SDL_PushEvent(&event);
	return interval;
}
#endif

void reset_timer(int timer_index) {
#ifndef USE_COMPAT_TIMER
	timer_last_counter[timer_index] = SDL_GetPerformanceCounter();
#endif
}

/* fudge: FEATHER_FALL_LENGTH seconds (18.75) in timer ticks, without floats */
int get_feather_fall_length(int timer_index) {
	return 1875 * fps / (100 * wait_time[timer_index]);
}

void set_timer_length(int timer_index, int length) {
	int previous_wait = wait_time[timer_index];
	wait_time[timer_index] = length;
	if (!fixes->fix_quicksave_during_feather || is_feather_fall == 0 ||
			previous_wait < custom->base_speed || previous_wait > custom->fight_speed ||
			previous_wait == length) {
		return;
	}
	/* there are more ticks per second in base mode vs fight mode so */
	/* feather fall length needs to be recalculated */
	if (is_feather_fall > MAX(fps / previous_wait, fps / length)) {
		is_feather_fall = is_feather_fall * previous_wait / length;
	}
}

void start_timer(int timer_index, int length) {
#ifdef USE_REPLAY
	if (replaying && skipping_replay) return;
#endif
#ifndef USE_COMPAT_TIMER
	timer_last_counter[timer_index] = SDL_GetPerformanceCounter();
#endif
	wait_time[timer_index] = length;
}

void toggle_fullscreen(void) {
}

bool ignore_tab = false;

void process_events() {
	/* Process all events in the queue. */
	/* Previously, this procedure would wait for *one* event and process it, then return. */
	/* Much like the x86 HLT instruction. */
	/* (We still want to process all events in the queue. For instance, there might be */
	/* simultaneous SDL2 KEYDOWN and TEXTINPUT events.) */
	SDL_Event event;
	while (SDL_PollEvent(&event) == 1) { /* while there are still events to be processed */
		switch (event.type) {
			case SDL_KEYDOWN:
			{
				int modifier = event.key.keysym.mod;
				int scancode = event.key.keysym.scancode;

				/* Handle these separately, so they won't interrupt things that are usually interrupted by a keypress. (pause, cutscene) */
#ifdef USE_FAST_FORWARD
				if (scancode == SDL_SCANCODE_GRAVE) {
					init_timer(BASE_FPS * FAST_FORWARD_RATIO); /* fast-forward on */
					audio_speed = FAST_FORWARD_RATIO;
					break;
				}
#endif
#ifdef USE_SCREENSHOT
				if (scancode == SDL_SCANCODE_F12) {
					if (modifier & KMOD_SHIFT) {
						save_level_screenshot((modifier & KMOD_CTRL) != 0);
					} else {
						save_screenshot();
					}
				} else
#endif
#ifdef USE_MENU
				if (escape_key_suppressed &&
						(scancode == SDL_SCANCODE_BACKSPACE || (enable_pause_menu && scancode == SDL_SCANCODE_ESCAPE))
				) {
					break; /* Prevent repeated keystrokes opening/closing the menu as long as the key is held down. */
				} else
#endif
				if ((modifier & KMOD_ALT) &&
				    scancode == SDL_SCANCODE_RETURN)
				{
					/* Only if the Enter key was pressed down right now. */
					if ((key_states[scancode] & KEYSTATE_HELD) == 0) {
						/* Alt+Enter: toggle fullscreen mode */
						toggle_fullscreen();
						key_states[scancode] |= KEYSTATE_HELD | KEYSTATE_HELD_NEW;
					}
				} else {
					last_any_key_scancode = scancode; /* for showmessage_any_key */
					key_states[scancode] |= KEYSTATE_HELD | KEYSTATE_HELD_NEW;
					switch (scancode) {
						/* Keys that are ignored by themselves: */
						case SDL_SCANCODE_LCTRL:
						case SDL_SCANCODE_LSHIFT:
						case SDL_SCANCODE_LALT:
						case SDL_SCANCODE_LGUI:
						case SDL_SCANCODE_RCTRL:
						case SDL_SCANCODE_RSHIFT:
						case SDL_SCANCODE_RALT:
						case SDL_SCANCODE_RGUI:
						case SDL_SCANCODE_CAPSLOCK:
						case SDL_SCANCODE_SCROLLLOCK:
						case SDL_SCANCODE_NUMLOCKCLEAR:
						case SDL_SCANCODE_APPLICATION:
						case SDL_SCANCODE_PRINTSCREEN:
						case SDL_SCANCODE_VOLUMEUP:
						case SDL_SCANCODE_VOLUMEDOWN:
						/* Why are there two mute key codes? */
						case SDL_SCANCODE_MUTE:
						case SDL_SCANCODE_AUDIOMUTE:
						case SDL_SCANCODE_PAUSE:
							break;

						default:
							/* If Alt is held down from Alt+Tab: ignore it until it's released. */
							if (scancode == SDL_SCANCODE_TAB && ignore_tab) break;

							last_key_scancode = scancode;
							if (modifier & KMOD_SHIFT) last_key_scancode |= WITH_SHIFT;
							if (modifier & KMOD_CTRL ) last_key_scancode |= WITH_CTRL ;
							if (modifier & KMOD_ALT  ) last_key_scancode |= WITH_ALT  ;
					}

#ifdef USE_AUTO_INPUT_MODE
					switch (scancode) {
						/* Keys that are used for keyboard control: */
						case SDL_SCANCODE_LSHIFT:
						case SDL_SCANCODE_RSHIFT:
						case SDL_SCANCODE_LEFT:
						case SDL_SCANCODE_RIGHT:
						case SDL_SCANCODE_UP:
						case SDL_SCANCODE_DOWN:
						case SDL_SCANCODE_CLEAR:
						case SDL_SCANCODE_HOME:
						case SDL_SCANCODE_PAGEUP:
						case SDL_SCANCODE_KP_2:
						case SDL_SCANCODE_KP_4:
						case SDL_SCANCODE_KP_5:
						case SDL_SCANCODE_KP_6:
						case SDL_SCANCODE_KP_7:
						case SDL_SCANCODE_KP_8:
						case SDL_SCANCODE_KP_9:
							if (!is_keyboard_mode) {
								is_keyboard_mode = 1;
								is_joyst_mode = 0;
							}
					}
#endif
				}
				break;
			}
			case SDL_KEYUP:
				/* If Alt was held down from Alt+Tab but now it's released: stop ignoring Tab. */
				if (event.key.keysym.scancode == SDL_SCANCODE_TAB && ignore_tab) ignore_tab = false;

#ifdef USE_FAST_FORWARD
				if (event.key.keysym.scancode == SDL_SCANCODE_GRAVE) {
					init_timer(BASE_FPS); /* fast-forward off */
					audio_speed = 1;
					break;
				}
#endif

				key_states[event.key.keysym.scancode] &= ~KEYSTATE_HELD;
#ifdef USE_MENU
				/* Prevent repeated keystrokes opening/closing the menu as long as the key is held down. */
				if (event.key.keysym.scancode == SDL_SCANCODE_BACKSPACE || event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
					escape_key_suppressed = false;
				}
#endif
				break;
			case SDL_QUIT:
#ifdef USE_MENU
				if (is_menu_shown) {
					menu_was_closed();
				}
#endif
				quit(0);
				break;
		}
	}
}

void idle() {
	/* fudge: time only moves while messages are taken, and many loops wait on idle() alone */
	SDL_Delay(1);
	process_events();
	update_screen();
}

void do_simple_wait(int timer_index) {
#ifdef USE_REPLAY
	if ((replaying && skipping_replay) || is_validate_mode) return;
#endif
	update_screen();
	while (! has_timer_stopped(timer_index)) {
		SDL_Delay(1);
		process_events();
	}
}

word word_1D63A = 1;
int do_wait(int timer_index) {
#ifdef USE_REPLAY
	if ((replaying && skipping_replay) || is_validate_mode) return 0;
#endif
	update_screen();
	while (! has_timer_stopped(timer_index)) {
		int key;
		SDL_Delay(1);
		process_events();
		key = do_paused();
		if (key != 0 && (word_1D63A != 0 || key == 0x1B)) return 1;
	}
	return 0;
}

#ifdef USE_COMPAT_TIMER
SDL_TimerID global_timer = 0;
#endif
/* seg009:78E9 */
void init_timer(int frequency) {
	perf_frequency = SDL_GetPerformanceFrequency();
#ifndef USE_COMPAT_TIMER
	fps = frequency;
	perf_counters_per_tick = perf_frequency / fps;
#else
	global_timer = SDL_AddTimer(1000/frequency, timer_callback, NULL);
	if (global_timer != 0) {
		if (!SDL_RemoveTimer(global_timer)) {
			sdlperror("init_timer: SDL_RemoveTimer");
		}
	}
	if (global_timer == 0) {
		sdlperror("init_timer: SDL_AddTimer");
		quit(1);
	}
#endif
}

/* seg009:35F6 */
void set_clip_rect(const rect_type* rect) {
	SDL_Rect clip_rect;
	rect_to_sdlrect(rect, &clip_rect);
	SDL_SetClipRect(current_target_surface, &clip_rect);
}

/* seg009:365C */
void reset_clip_rect() {
	SDL_SetClipRect(current_target_surface, NULL);
}

/* seg009:1983 */
void set_bg_attr(int vga_pal_index,int hc_pal_index) {
	/* stub */
#ifdef USE_FLASH
	/*palette[vga_pal_index] = vga_palette[hc_pal_index]; */
	if (!enable_flash) return;
	if (vga_pal_index == 0) {
		SDL_Rect rect;
		rgb_type palette_color;
		uint32_t rgb_color;
		/*
		if (SDL_SetAlpha(offscreen_surface, SDL_SRCALPHA, 0) != 0) {
			sdlperror("set_bg_attr: SDL_SetAlpha");
			quit(1);
		}
		*/
		/* Make the black pixels transparent. */
		if (SDL_SetColorKey(offscreen_surface, SDL_TRUE, 0) != 0) {	/* SDL_SRCCOLORKEY old */
			sdlperror("set_bg_attr: SDL_SetColorKey");
			quit(1);
		}
		rect.x = 0;
		rect.y = 0;
		rect.w = offscreen_surface->w;
		rect.h = offscreen_surface->h;
		palette_color = palette[hc_pal_index];
		rgb_color = SDL_MapRGB(onscreen_surface_->format, palette_color.r<<2, palette_color.g<<2, palette_color.b<<2) /*& 0xFFFFFF*/;
		/*SDL_UpdateRect(onscreen_surface_, 0, 0, 0, 0); */
		/* First clear the screen with the color of the flash. */
		if (safe_SDL_FillRect(onscreen_surface_, &rect, rgb_color) != 0) {
			sdlperror("set_bg_attr: SDL_FillRect");
			quit(1);
		}
		/*SDL_UpdateRect(onscreen_surface_, 0, 0, 0, 0); */
		if (upside_down) {
			flip_screen(offscreen_surface);
		}
		/* Then draw the offscreen image onto it. */
		if (SDL_BlitSurface(offscreen_surface, &rect, onscreen_surface_, &rect) != 0) {
			sdlperror("set_bg_attr: SDL_BlitSurface");
			quit(1);
		}
#ifdef USE_LIGHTING
		if (hc_pal_index == 0) update_lighting(&rect_top);
#endif
		if (upside_down) {
			flip_screen(offscreen_surface);
		}
		/* And show it! */
/*		update_screen(); */
		/* Give some time to show the flash. */
		/*SDL_Flip(onscreen_surface_); */
/*		if (hc_pal_index != 0) SDL_Delay(2*(1000/60)); */
		/*SDL_Flip(onscreen_surface_); */
		/*
		if (SDL_SetAlpha(offscreen_surface, 0, 0) != 0) {
			sdlperror("set_bg_attr: SDL_SetAlpha");
			quit(1);
		}
		*/
		if (SDL_SetColorKey(offscreen_surface, 0, 0) != 0) {
			sdlperror("set_bg_attr: SDL_SetColorKey");
			quit(1);
		}
	}
#endif /* USE_FLASH */
}

/* seg009:07EB */
rect_type* offset4_rect_add(rect_type* dest,const rect_type* source,int d_left,int d_top,int d_right,int d_bottom) {
	*dest = *source;
	dest->left += d_left;
	dest->top += d_top;
	dest->right += d_right;
	dest->bottom += d_bottom;
	return dest;
}

/* seg009:3AA5 */
rect_type* offset2_rect(rect_type* dest,const rect_type *source,int delta_x,int delta_y) {
	dest->top    = source->top    + delta_y;
	dest->left   = source->left   + delta_x;
	dest->bottom = source->bottom + delta_y;
	dest->right  = source->right  + delta_x;
	return dest;
}

#ifdef USE_FADE
/* seg009:19EF */
void fade_in_2(surface_type* source_surface,int which_rows) {
	palette_fade_type* palette_buffer;
	if (graphics_mode == gmMcgaVga) {
		palette_buffer = make_pal_buffer_fadein(source_surface, which_rows, 2);
		while (fade_in_frame(palette_buffer) == 0) {
			process_events(); /* modified */
			do_paused();
		}
		pal_restore_free_fadein(palette_buffer);
	} else {
		/* ... */
	}
}

/* seg009:1A51 */
palette_fade_type* make_pal_buffer_fadein(surface_type* source_surface,int which_rows,int wait_time) {
	palette_fade_type* palette_buffer;
	word curr_row_mask;
	word curr_row;
	palette_buffer = (palette_fade_type*) malloc(sizeof(palette_fade_type));
	palette_buffer->which_rows = which_rows;
	palette_buffer->wait_time = wait_time;
	palette_buffer->fade_pos = 0x40;
	palette_buffer->proc_restore_free = &pal_restore_free_fadein;
	palette_buffer->proc_fade_frame = &fade_in_frame;
	read_palette_256(palette_buffer->original_pal);
	memcpy(palette_buffer->faded_pal, palette_buffer->original_pal, sizeof(palette_buffer->faded_pal));
	for (curr_row = 0, curr_row_mask = 1; curr_row < 0x10; ++curr_row, curr_row_mask<<=1) {
		if (which_rows & curr_row_mask) {
			memset(palette_buffer->faded_pal + (curr_row<<4), 0, sizeof(rgb_type[0x10]));
			set_pal_arr(curr_row<<4, 0x10, NULL);
		}
	}
	/*method_1_blit_rect(onscreen_surface_, source_surface, &screen_rect, &screen_rect, 0); */
	/* for RGB */
	/*method_5_rect(&screen_rect, 0, color_0_black); */
	return palette_buffer;
}

/* seg009:1B64 */
void pal_restore_free_fadein(palette_fade_type* palette_buffer) {
	set_pal_256(palette_buffer->original_pal);
	free(palette_buffer);
	/* for RGB */
	method_1_blit_rect(onscreen_surface_, offscreen_surface, &screen_rect, &screen_rect, 0);
}

/* seg009:1B88 */
int fade_in_frame(palette_fade_type* palette_buffer) {
word current_row_mask;
word start;
int h;
int on_stride;
int off_stride;
int fade_pos;
int y;
/*	void* var_12; */
	/**/start_timer(timer_1, palette_buffer->wait_time); /* too slow? */

	/*printf("start ticks = %u\n",SDL_GetTicks()); */
	--palette_buffer->fade_pos;
	for (start=0,current_row_mask=1; start<0x100; start+=0x10, current_row_mask<<=1) {
		if (palette_buffer->which_rows & current_row_mask) {
			word column;
			/*var_12 = palette_buffer-> */
			rgb_type* original_pal_ptr = palette_buffer->original_pal + start;
			rgb_type* faded_pal_ptr = palette_buffer->faded_pal + start;
			for (column = 0; column<0x10; ++column) {
				if (original_pal_ptr[column].r > palette_buffer->fade_pos) {
					++faded_pal_ptr[column].r;
				}
				if (original_pal_ptr[column].g > palette_buffer->fade_pos) {
					++faded_pal_ptr[column].g;
				}
				if (original_pal_ptr[column].b > palette_buffer->fade_pos) {
					++faded_pal_ptr[column].b;
				}
			}
		}
	}
	for (start = 0, current_row_mask = 1; start<0x100; start+=0x10, current_row_mask<<=1) {
		if (palette_buffer->which_rows & current_row_mask) {
			set_pal_arr(start, 0x10, palette_buffer->faded_pal + start);
		}
	}

	h = offscreen_surface->h;
	if (SDL_LockSurface(onscreen_surface_) != 0) {
		sdlperror("fade_in_frame: SDL_LockSurface");
		quit(1);
	}
	if (SDL_LockSurface(offscreen_surface) != 0) {
		sdlperror("fade_in_frame: SDL_LockSurface");
		quit(1);
	}
	on_stride = onscreen_surface_->pitch;
	off_stride = offscreen_surface->pitch;
	fade_pos = palette_buffer->fade_pos;
	for (y = 0; y < h; ++y) {
		int x;
		byte* on_pixel_ptr = (byte*)onscreen_surface_->pixels + on_stride * y;
		byte* off_pixel_ptr = (byte*)offscreen_surface->pixels + off_stride * y;
		for (x = 0; x < on_stride; ++x) {
			/*if (*off_pixel_ptr > palette_buffer->fade_pos) *pixel_ptr += 4; */
			int v = *off_pixel_ptr - fade_pos*4;
			if (v<0) v=0;
			*on_pixel_ptr = v;
			++on_pixel_ptr; ++off_pixel_ptr;
		}
	}
	SDL_UnlockSurface(onscreen_surface_);
	SDL_UnlockSurface(offscreen_surface);

	/*SDL_UpdateRect(onscreen_surface_, 0, 0, 0, 0); // debug */

	/**/do_simple_wait(1); /* can interrupt fading of cutscene */
	/*do_wait(timer_1); // can interrupt fading of main title */
	/*printf("end ticks = %u\n",SDL_GetTicks()); */
	return palette_buffer->fade_pos == 0;
}

/* seg009:1CC9 */
void fade_out_2(int rows) {
	palette_fade_type* palette_buffer;
	if (graphics_mode == gmMcgaVga) {
		palette_buffer = make_pal_buffer_fadeout(rows, 2);
		while (fade_out_frame(palette_buffer) == 0) {
			process_events(); /* modified */
			do_paused();
		}
		pal_restore_free_fadeout(palette_buffer);
	} else {
		/* ... */
	}
}

/* seg009:1D28 */
palette_fade_type* make_pal_buffer_fadeout(int which_rows,int wait_time) {
	palette_fade_type* palette_buffer;
	palette_buffer = (palette_fade_type*) malloc(sizeof(palette_fade_type));
	palette_buffer->which_rows = which_rows;
	palette_buffer->wait_time = wait_time;
	palette_buffer->fade_pos = 00; /* modified */
	palette_buffer->proc_restore_free = &pal_restore_free_fadeout;
	palette_buffer->proc_fade_frame = &fade_out_frame;
	read_palette_256(palette_buffer->original_pal);
	memcpy(palette_buffer->faded_pal, palette_buffer->original_pal, sizeof(palette_buffer->faded_pal));
	/* for RGB */
	method_1_blit_rect(onscreen_surface_, offscreen_surface, &screen_rect, &screen_rect, 0);
	return palette_buffer;
}

/* seg009:1DAF */
void pal_restore_free_fadeout(palette_fade_type* palette_buffer) {
	surface_type* surface;
	surface = current_target_surface;
	current_target_surface = onscreen_surface_;
	draw_rect(&screen_rect, color_0_black);
	current_target_surface = surface;
	set_pal_256(palette_buffer->original_pal);
	free(palette_buffer);
	/* for RGB */
	method_5_rect(&screen_rect, 0, color_0_black);
}

/* seg009:1DF7 */
int fade_out_frame(palette_fade_type* palette_buffer) {
	word current_row_mask;
	word start;
	int h;
	int on_stride;
	int off_stride;
	int fade_pos;
	int y;
	word finished_fading = 1;
	++palette_buffer->fade_pos; /* modified */
	/**/start_timer(timer_1, palette_buffer->wait_time); /* too slow? */
	for (start=0,current_row_mask=1; start<0x100; start+=0x10, current_row_mask<<=1) {
		if (palette_buffer->which_rows & current_row_mask) {
			word column;
			/*var_12 = palette_buffer-> */
			/*original_pal_ptr = palette_buffer->original_pal + start; */
			rgb_type* faded_pal_ptr = palette_buffer->faded_pal + start;
			for (column = 0; column<0x10; ++column) {
				byte* curr_color_ptr = &faded_pal_ptr[column].r;
				if (*curr_color_ptr != 0) {
					--*curr_color_ptr;
					finished_fading = 0;
				}
				curr_color_ptr = &faded_pal_ptr[column].g;
				if (*curr_color_ptr != 0) {
					--*curr_color_ptr;
					finished_fading = 0;
				}
				curr_color_ptr = &faded_pal_ptr[column].b;
				if (*curr_color_ptr != 0) {
					--*curr_color_ptr;
					finished_fading = 0;
				}
			}
		}
	}
	for (start = 0, current_row_mask = 1; start<0x100; start+=0x10, current_row_mask<<=1) {
		if (palette_buffer->which_rows & current_row_mask) {
			set_pal_arr(start, 0x10, palette_buffer->faded_pal + start);
		}
	}

	h = offscreen_surface->h;
	if (SDL_LockSurface(onscreen_surface_) != 0) {
		sdlperror("fade_out_frame: SDL_LockSurface");
		quit(1);
	}
	if (SDL_LockSurface(offscreen_surface) != 0) {
		sdlperror("fade_out_frame: SDL_LockSurface");
		quit(1);
	}
	on_stride = onscreen_surface_->pitch;
	off_stride = offscreen_surface->pitch;
	fade_pos = palette_buffer->fade_pos;
	for (y = 0; y < h; ++y) {
		int x;
		byte* on_pixel_ptr = (byte*)onscreen_surface_->pixels + on_stride * y;
		byte* off_pixel_ptr = (byte*)offscreen_surface->pixels + off_stride * y;
		for (x = 0; x < on_stride; ++x) {
			/*if (*pixel_ptr >= 4) *pixel_ptr -= 4; */
			int v = *off_pixel_ptr - fade_pos*4;
			if (v<0) v=0;
			*on_pixel_ptr = v;
			++on_pixel_ptr; ++off_pixel_ptr;
		}
	}
	SDL_UnlockSurface(onscreen_surface_);
	SDL_UnlockSurface(offscreen_surface);

	do_simple_wait(timer_1); /* can interrupt fading of cutscene */
	return finished_fading;
}

/* seg009:1F28 */
void read_palette_256(rgb_type* target) {
	int i;
	for (i = 0; i < 256; ++i) {
		target[i] = palette[i];
	}
}

/* seg009:1F5E */
void set_pal_256(rgb_type* source) {
	int i;
	for (i = 0; i < 256; ++i) {
		palette[i] = source[i];
	}
}
#endif /* USE_FADE */

void set_chtab_palette(chtab_type* chtab, byte* colors, int n_colors) {
	if (chtab != NULL) {
		int i;
		SDL_Color* scolors = (SDL_Color*) malloc(n_colors*sizeof(SDL_Color));
		/*printf("scolors\n",i); */
		for (i = 0; i < n_colors; ++i) {
			/*printf("i=%d\n",i); */
			scolors[i].r = *colors << 2; ++colors;
			scolors[i].g = *colors << 2; ++colors;
			scolors[i].b = *colors << 2; ++colors;
			scolors[i].a = SDL_ALPHA_OPAQUE; /* the SDL2 SDL_Color struct has an alpha component */
		}

		/* Color 0 of the palette data is not used, it is replaced by the background color. */
		/* Needed for correct alternate colors (v1.3) of level 8. */
		scolors[0].r = scolors[0].g = scolors[0].b = 0;
		scolors[0].a = SDL_ALPHA_TRANSPARENT;

		/*printf("setcolors\n",i); */
		for (i = 0; i < chtab->n_images; ++i) {
			/*printf("i=%d\n",i); */
			image_type* current_image = chtab->images[i];
			if (current_image != NULL) {

				int n_colors_to_be_set = n_colors;
				SDL_Palette* current_palette = current_image->format->palette;

				/* Fix crashing with the guard graphics of Christmas of Persia. */
				if (current_palette != NULL) {
					/* one of the guard images (i=25) is only a single transparent pixel */
					/* this caused SDL_SetPaletteColors to fail, I think because that palette contains only 2 colors */
					if (current_palette->ncolors < n_colors_to_be_set) {
						n_colors_to_be_set = current_palette->ncolors;
					}
					if (SDL_SetPaletteColors(current_palette, scolors, 0, n_colors_to_be_set) != 0) {
						sdlperror("set_chtab_palette: SDL_SetPaletteColors");
						quit(1);
					}
				}
			}
		}
		free(scolors);
	}
}

int has_timer_stopped(int timer_index) {
#ifdef USE_COMPAT_TIMER
	return wait_time[timer_index] == 0;
#else
#ifdef USE_REPLAY
	if ((replaying && skipping_replay) || is_validate_mode) return true;
#endif
	/*PSP: overshoot always too big, 333mhz mandatory to read input! */
	Uint32 current_counter = SDL_GetPerformanceCounter();
	int ticks_elapsed = (int)((current_counter / perf_counters_per_tick) - (timer_last_counter[timer_index] / perf_counters_per_tick));
	int overshoot = ticks_elapsed - wait_time[timer_index];
	if (overshoot >= 0) {
/*		float milliseconds_elapsed = (current_counter - timer_last_counter[timer_index]) * milliseconds_per_counter; */
/*		printf("timer %d:   frametime (ms) = %5.1f    fps = %.1f    timer ticks elapsed = %d\n", timer_index, milliseconds_elapsed, 1000.0f / milliseconds_elapsed, ticks_elapsed); */
		if (overshoot > 0 && overshoot <= 3) {
			current_counter -= overshoot * perf_counters_per_tick;
		}
		timer_last_counter[timer_index] = current_counter;
		return true;
	} else {
		return false;
	}
#endif
}
