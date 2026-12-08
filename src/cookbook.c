#include "cookbook.h"

CookBook cookBook = {
	.ids = 0,
	.recipes = 0,
	.nubs = 0,
};

void initCookBook(int ids, int nubs, int stats) {
	cookBook.recipes = calloc(sizeof(FormRecipe), ids);
	cookBook.ids = ids;
	cookBook.nubs = max(3, nubs);
	cookBook.infos = calloc(sizeof(NubInfo), cookBook.nubs);
	cookBook.infos[0] = (NubInfo){"Render", inspectNub};
	cookBook.infos[1] = (NubInfo){"Control", inspectNub};
	cookBook.infos[2] = (NubInfo){"Stats", inspectStats};
	cookBook.names = calloc(sizeof(StatName), stats);
	cookBook.stats = stats;
}

void destroyForm(void *form) {
	Form *f = form;
	if (cookBook.recipes) {
		if (f->id < cookBook.ids) {
			cookBook.recipes[f->id].delete(f);
			return;
		}
	}
	freeForm(form);
}

void freeCookBook() {
	if (cookBook.recipes != 0) {
		free(cookBook.recipes);
		cookBook.recipes = 0;
		cookBook.ids = 0;
		free(cookBook.infos);
		cookBook.infos = 0;
		cookBook.nubs = 0;
		free(cookBook.names);
		cookBook.names = 0;
		cookBook.stats = 0;
	}
}

bool saving = false;

void writeWorld(char *file) {
	if(saving) {
		debugPrintf("cant sav while saving\n");
		return;
	}
	saving = true;
	FILE *fptr = fopen(file, "wb");
	World *w = getWorld();
	int sizes[3] = {w->x, w->y, FORMS_PER_CELL};
	fwrite(sizes, sizeof(int), 3, fptr);
	int empty = -1;
	int formEnd = -2;
	//debugPrintf("\nWriting world of size %i, %i, %i\n", sizes[0], sizes[1], sizes[2]);
	//for (int i = 0; i < w->x * w->y; i++) {
	for (int y = 0; y < w->y; y++) {
		for (int x = 0; x < w->x; x++) {
		Cell c = w->map[(y*w->x)+x];
		for (int j = 0; j < FORMS_PER_CELL; j++) {
			Form *f = c.within[j];
			if (f && f->id >= 0 && f->id < cookBook.ids) {
				//debugPrintf("  writing %i at %i, %i\n", f->id, x, y);
				fwrite(&f->id, sizeof(int), 1, fptr);
				Stat *statBlock = getStatBlock(f);
				if (statBlock) {
					int num = statBlock[0].value - 1;
					if (num >= 0 && num < 10) {
						float stats[num];
						int ids[num];
						int count = 0;
						for (int k = 1; k < statBlock[0].value; k++) {
							if (statBlock[k].id >= 0 && statBlock[k].id < cookBook.stats) {
								stats[count] = statBlock[k].value;
								stats[count] = statBlock[k].id;
								count++;
							}
						}
						//debugPrintf("    writing %i stats\n", num);
						fwrite(&count, sizeof(int), 1, fptr);
						for (int k = 0; k < count; k++) {
							fwrite(ids + k, sizeof(int), 1, fptr);
							fwrite(stats + k, sizeof(float), 1, fptr);
							//debugPrintf("     id: %i, val: %f\n", stats[k].id, stats[k].value);
						}
					} else {
						fwrite(&formEnd, sizeof(int), 1 ,fptr);
						debugPrintf("ERROR\n");
					}
				} else {
					fwrite(&formEnd, sizeof(int), 1 ,fptr);
				}
			} else {
				fwrite(&empty, sizeof(int), 1, fptr);
			}
		}
	}
	}
	fclose(fptr);
	saving = false;
}

bool loadWorld(char *file) {
	FILE *fptr = fopen(file, "rb");
	if (fptr != NULL) {
		int sizes[3];// = readBinaryInt(fptr, 3);
		if (fread(sizes, sizeof(int), 3, fptr) != 3) {
			debugPrintf("Corrupted save, failed to read dimensions\n");
			fclose(fptr);
			return false;
		}
		if (sizes[2] > FORMS_PER_CELL) {
			debugWrite("Forms per cell mismatch");
			fclose(fptr);
			return false;
		}
		World *w = getWorld();
		if (w->map) {
			freeWorld();
		}
		makeWorld(sizes[0], sizes[1]);
		w = getWorld();
		//debugPrintf("\nloading world of size %i, %i, %i\n", sizes[0], sizes[1], sizes[2]);
		for (int y = 0; y < w->y; y++) {
			for (int x = 0; x < w->x; x++) {
				for (int i = 0; i < FORMS_PER_CELL; i++) {
					int id = -69;
					fread(&id, sizeof(int), 1, fptr);
					if (id >= 0 && id < cookBook.ids) {
						FormRecipe r = cookBook.recipes[id];
						Form *f = cookBook.recipes[id].spawn(x, y);
						if (!f) {
							debugPrintf("error couldnt place form %i at %i, %i\n", id, x, y);	
						}
						//debugPrintf("  created form id: %i at %i, %i\n", id, x, y);
						int stats;
						fread(&stats, sizeof(int), 1, fptr);
						if (stats != -2) {
							//debugPrintf("   got stats %i\n", stats);
							if (stats < 0 || stats > 10) {
								debugPrintf("error reading stats of %i at %i %i. got %i\n", id, x, y, stats);
								fclose(fptr);
								return false;
							}
							//we have stats
							for (int j = 0; j < stats; j++) {
								int id;
								float value;
								fread(&id, sizeof(int), 1, fptr);
								fread(&value, sizeof(float), 1, fptr);
								float *stat = getStat(f, id);
								if (stat) {
									*stat = value;
								}
								//debugPrintf("    loaded stat %i with value %f\n", id, value);
							}
							//fread(&stats, sizeof(int), 1 ,fptr);
						}
					}
				}
				/*
				//make block big enough for max Forms
				int idBlock[FORMS_PER_CELL];
				//only read the given amount
				fread(idBlock, sizeof(int), sizes[2], fptr);
				for (int i = 0; i < sizes[2]; i++) {
					if (idBlock[i] >= 0 && idBlock[i] < cookBook.ids) {
						FormRecipe r = cookBook.recipes[idBlock[i]];
						Form *f = cookBook.recipes[idBlock[i]].spawn(x, y);
					}
				}
				*/
			}
		}
		fclose(fptr);
		return true;
	}
	return false;
}

int inspectNub(Nub *nub, char *buff, int capacity) {
	if (nub) {
		return snprintf(buff, capacity, "%s\n", cookBook.infos[nub->type].type);
	} else {
		return 0;
	}
}

int inspectStats(Nub *nub, char *buff, int capacity) {
	int written = 0;
	if (nub) {
		Stat *stats = nub->data;
		int num = stats[0].value;
		written += snprintf(buff, capacity, "Stats\n", 0);
		for (int i = 1; i < num; i++) {
			char *name = 0;
			if (stats[i].id >= 0 && stats[i].id < cookBook.stats) {
				name = cookBook.names[stats[i].id].name;
			}
			if (name) {
				written += snprintf(buff + written, capacity - written, "  %s: %f\n", name, stats[i].value);

			} else {
				written += snprintf(buff + written, capacity - written, "  %i: %f\n", stats[i].id, stats[i].value);
			}
		}
	}
	return written;
}

