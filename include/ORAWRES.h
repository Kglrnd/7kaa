/*
 * Seven Kingdoms: Ancient Adversaries
 *
 * Copyright 1997,1998 Enlight Software Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

//Filename    : ORAWRES.H
//Description : Header file of object RawRes

#ifndef __ORAWRES_H
#define __ORAWRES_H

#ifndef __ORES_H
#include <ORES.h>
#endif

#ifndef __ODYNARR_H
#include <ODYNARR.h>
#endif

//------------- define constant --------------//

#define MAX_RAW			 		    3
#define MAX_PRODUCT					 3
#define MAX_RAW_RESERVE_QTY	20000

//------------ define icon size -------------//

enum { RAW_SMALL_ICON_WIDTH=10,
		 RAW_SMALL_ICON_HEIGHT=10,
		 RAW_LARGE_ICON_WIDTH=32,
		 RAW_LARGE_ICON_HEIGHT=32
	  };

//----------- Define raw material types ---------//

enum { RAW_CLAY=1,
		 RAW_COPPER,
		 RAW_IRON,		 };

//------------ Define struct RawRec ---------------//

struct RawRec
{
	enum { NAME_LEN=12, TERA_TYPE_LEN=1 };

	char name[NAME_LEN];
	char tera_type[TERA_TYPE_LEN];
};

//------------- Define struct RawInfo --------------//

struct RawInfo
{
public:
	enum { NAME_LEN=20 };

	char	raw_id;
	char 	name[NAME_LEN+1];
	char  tera_type;

	DynArray raw_supply_firm_array;
	DynArray product_supply_firm_array;

public:
	RawInfo();

	void 		add_raw_supply_firm(short firmRecno);
	void 		add_product_supply_firm(short firmRecno);

	short		get_raw_supply_firm(short recNo) 		{ return *( (short*) raw_supply_firm_array.get(recNo) ); }
	short		get_product_supply_firm(short recNo) 	{ return *( (short*) product_supply_firm_array.get(recNo) ); }
};

//----------- Define class RawRes ---------------//

class RawRes
{
public:
	short    	raw_count;
	RawInfo* 	raw_info_array;

	char	   	init_flag;

	Resource    res_icon;

public:
	RawRes();

	void 		init();
	void 		deinit();

	void		next_day();
	void		update_supply_firm();

	void  	put_small_product_icon(int x, int y, int rawId);
	void		put_small_raw_icon(int x, int y, int rawId);
	const char*	product_name(int rawId);

	char* 	large_product_icon(int rawId)	{ return res_icon.read(rawId); }
	char* 	small_product_icon(int rawId) { return res_icon.read(MAX_RAW+rawId); }
	char* 	large_raw_icon(int rawId)		{ return res_icon.read(MAX_RAW*2+rawId); }
	char* 	small_raw_icon(int rawId)		{ return res_icon.read(MAX_RAW*3+rawId); }

	int  		write_file(File*);
	int  		read_file(File*);

	RawInfo* operator[](int rawId);      // pass rawId  as recno

	//------- world market: prices vary with supply and demand -------//

	float		raw_price_factor[MAX_RAW];					// 0.25 to 3.0 times the classic price
	float		product_price_factor[MAX_PRODUCT];
	float		last_raw_price_factor[MAX_RAW];			// a month ago, for the trend
	float		last_product_price_factor[MAX_PRODUCT];
	float		raw_supply_ratio[MAX_RAW];					// supply / demand of the last month
	float		product_supply_ratio[MAX_PRODUCT];

	enum { PRICE_HISTORY_MONTHS = 24 };
	float		price_history[MAX_RAW+MAX_PRODUCT][PRICE_HISTORY_MONTHS];	// monthly price factors, raw materials first, the last one is the newest

	static constexpr float RAW_NORMAL_SUPPLY_RATIO     = 3.2f;		// the usual supply/demand ratios, measured over many AI games:
	static constexpr float PRODUCT_NORMAL_SUPPLY_RATIO = 1.5f;		// mines always keep large stocks, so raw materials are more plentiful

	void		init_prices();
	void		next_month();
	void		update_prices();

	float		raw_price(int rawId);						// price per unit of a raw material between kingdoms
	float		product_price(int rawId);					// price per unit of a product between kingdoms
	float		consumer_price(int rawId);					// price per unit of a product sold to towns
	float		demand_factor(int rawId);					// towns buy less of expensive products
	static float local_price_factor(float stockQty, float maxStockQty);	// a full market sells cheaper, an empty one dearer

private:
	void 		load_all_info();
};

extern RawRes raw_res;

//----------------------------------------------------//

#endif
