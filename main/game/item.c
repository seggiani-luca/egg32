#include "include/item.h"

// item.c

#include "include/item.h"

edible_item edible_items[NUM_EDIBLE_ITEMS] = {
	{ .base = { .name = "Caramella",   .u = 16, .v = 6 }, .replenish = 3  },
	{ .base = { .name = "Cioccolati.", .u = 16, .v = 6 }, .replenish = 5  },
	{ .base = { .name = "Crostata",    .u = 18, .v = 6 }, .replenish = 18 },
	{ .base = { .name = "Quiche",      .u = 18, .v = 6 }, .replenish = 22 },
	{ .base = { .name = "Torta mele",  .u = 18, .v = 6 }, .replenish = 20 },
	{ .base = { .name = "Cheesecake",  .u = 18, .v = 6 }, .replenish = 25 },
	{ .base = { .name = "Ciambellone", .u = 18, .v = 6 }, .replenish = 18 },
	{ .base = { .name = "P. al sugo",  .u = 20, .v = 6 }, .replenish = 30 },
	{ .base = { .name = "P. al pesto", .u = 20, .v = 6 }, .replenish = 32 },
	{ .base = { .name = "P. al tonno", .u = 20, .v = 6 }, .replenish = 35 },
	{ .base = { .name = "P.  fagioli", .u = 20, .v = 6 }, .replenish = 38 },
	{ .base = { .name = "Brodo",       .u = 20, .v = 6 }, .replenish = 25 },
	{ .base = { .name = "Gnocchi",     .u = 20, .v = 6 }, .replenish = 30 },
	{ .base = { .name = "Ramen",       .u = 20, .v = 6 }, .replenish = 28 },
	{ .base = { .name = "Mela",        .u = 22, .v = 6 }, .replenish = 10 },
	{ .base = { .name = "Pesca",       .u = 22, .v = 6 }, .replenish = 8  },
	{ .base = { .name = "Albicocca",   .u = 22, .v = 6 }, .replenish = 6  },
	{ .base = { .name = "Pera",        .u = 22, .v = 6 }, .replenish = 10 },
	{ .base = { .name = "Limone",      .u = 22, .v = 6 }, .replenish = 5  },
	{ .base = { .name = "Arancia",     .u = 22, .v = 6 }, .replenish = 10 },
	{ .base = { .name = "Bistecca",    .u = 24, .v = 6 }, .replenish = 40 },
	{ .base = { .name = "Pane",        .u = 24, .v = 6 }, .replenish = 12 },
	{ .base = { .name = "Panino",      .u = 24, .v = 6 }, .replenish = 25 },
	{ .base = { .name = "Latte",       .u = 26, .v = 6 }, .replenish = 12 },
	{ .base = { .name = "Acqua",       .u = 26, .v = 6 }, .replenish = 0  },
	{ .base = { .name = "Aranciata",   .u = 26, .v = 6 }, .replenish = 5  },
	{ .base = { .name = "Cola",        .u = 26, .v = 6 }, .replenish = 5  },
	{ .base = { .name = "Cioccolata",  .u = 28, .v = 6 }, .replenish = 15 },
	{ .base = { .name = "Tramezzino",  .u = 28, .v = 6 }, .replenish = 25 },
	{ .base = { .name = "Ciliegie",    .u = 30, .v = 6 }, .replenish = 8  },
	{ .base = { .name = "Fragole",     .u = 30, .v = 6 }, .replenish = 8  },
	{ .base = { .name = "Banane",      .u = 30, .v = 6 }, .replenish = 15 },
};

shower_item shower_items[NUM_SHOWER_ITEMS] = {
	{ .base = { .name = "Spugna",      .u = 24, .v = 6 }, .replenish = 10 },
	{ .base = { .name = "Sapone",      .u = 28, .v = 6 }, .replenish = 35 },
	{ .base = { .name = "Asciugamano", .u = 28, .v = 6 }, .replenish = 2  },
	{ .base = { .name = "Shampoo",     .u = 26, .v = 6 }, .replenish = 24 },
	{ .base = { .name = "Balsamo",     .u = 26, .v = 6 }, .replenish = 16 },
	{ .base = { .name = "Maschera",    .u = 20, .v = 6 }, .replenish = 4  },
	{ .base = { .name = "Bagnodoccia", .u = 26, .v = 6 }, .replenish = 28 },
	{ .base = { .name = "Dentifricio", .u = 26, .v = 6 }, .replenish = 12 },
	{ .base = { .name = "Deodorante",  .u = 26, .v = 6 }, .replenish = 24 },
	{ .base = { .name = "Profumo",     .u = 26, .v = 6 }, .replenish = 30 },
	{ .base = { .name = "Pettine",     .u = 22, .v = 6 }, .replenish = 8  },
	{ .base = { .name = "Lima",        .u = 22, .v = 6 }, .replenish = 15 },
	{ .base = { .name = "Crema",       .u = 26, .v = 6 }, .replenish = 20 },
	{ .base = { .name = "Olio",        .u = 26, .v = 6 }, .replenish = 15 },
	{ .base = { .name = "Cuffia",      .u = 30, .v = 6 }, .replenish = 14 },
	{ .base = { .name = "Bagnoschiu.", .u = 26, .v = 6 }, .replenish = 30 },
};
