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

//Filename    : ORAWRES.CPP
//Description : Raw material resource object

#include <OINFO.h>
#include <OVGA.h>
#include <OHELP.h>
#include <OFONT.h>
#include <OSYS.h>
#include <OGAMESET.h>
#include <OF_FACT.h>
#include <OF_MINE.h>
#include <OF_MARK.h>
#include <ORAWRES.h>
#include <OTOWN.h>
#include <ONATION.h>
#include <AiLog.h>
#include <ConfigAdv.h>
#include <math.h>
#include "gettext.h"


//---------- #define constant ------------//

#define RAW_DB   "RAW"

//------- Begin of function RawRes::RawRes -----------//

RawRes::RawRes()
{
	init_flag=0;
}

//--------- End of function RawRes::RawRes -----------//


//---------- Begin of function RawRes::init -----------//
//
// This function must be called after a map is generated.
//
void RawRes::init()
{
	deinit();

	//----- open unit bitmap resource file -------//

	String str;

	str  = DIR_RES;
	str += "I_RAW.RES";

	res_icon.init(str, 1);  // 1-read all into buffer

	//------- load database information --------//

	load_all_info();

	init_prices();

	init_flag=1;
}
//---------- End of function RawRes::init -----------//


//---------- Begin of function RawRes::deinit -----------//

void RawRes::deinit()
{
	if( init_flag )
	{
		delete [] raw_info_array;
		init_flag=0;
   }
}
//---------- End of function RawRes::deinit -----------//


//------- Begin of function RawRes::load_all_info -------//
//
// Read in information of RAW.DBF into memory array
//
void RawRes::load_all_info()
{
   RawRec  *rawRec;
   RawInfo *rawInfo;
	int      i;
	Database *dbRaw = game_set.open_db(RAW_DB);

	raw_count = (short) dbRaw->rec_count();
	raw_info_array = new RawInfo[raw_count];

	//------ read in raw information array -------//

	for( i=0 ; i<raw_count ; i++ )
	{
		rawRec  = (RawRec*) dbRaw->read(i+1);
		rawInfo = raw_info_array+i;

		misc.rtrim_fld( rawInfo->name, rawRec->name, rawRec->NAME_LEN );
		rawInfo->raw_id    = i+1;
		rawInfo->tera_type = misc.atoi( rawRec->tera_type, rawRec->TERA_TYPE_LEN );
	}
}
//--------- End of function RawRes::load_all_info ---------//


//---------- Begin of function RawRes::next_day -----------//

void RawRes::next_day()
{
	if( info.game_date%15==0 )
		update_supply_firm();
}
//---------- End of function RawRes::next_day -----------//


//------- Begin of function RawRes::update_supply_firm -------//

void RawRes::update_supply_firm()
{
	//----- reset the supply array of each raw and product ----//

	for( int i=0 ; i<MAX_RAW ; i++ )
	{
		raw_info_array[i].raw_supply_firm_array.zap();
		raw_info_array[i].product_supply_firm_array.zap();
	}

	//---- locate for suppliers that supply the products needed ----//

	Firm* 		 firmPtr;
	FirmMine* 	 firmMine;
	FirmFactory* firmFactory;
	FirmMarket*  firmMarket;

	for( short firmRecno=firm_array.size() ; firmRecno>0 ; firmRecno-- )
	{
		if( firm_array.is_deleted(firmRecno) )
			continue;

		firmPtr = (Firm*) firm_array[firmRecno];

		//-------- factory as a potential supplier ------//

		if( firmPtr->firm_id == FIRM_FACTORY )
		{
			firmFactory = (FirmFactory*) firmPtr;

			if( firmFactory->product_raw_id &&
				 firmFactory->stock_qty > firmFactory->max_stock_qty / 5 )
			{
				raw_res[firmFactory->product_raw_id]->add_product_supply_firm(firmRecno);
			}
		}

		//-------- mine as a potential supplier ------//

		if( firmPtr->firm_id == FIRM_MINE )
		{
			firmMine = (FirmMine*) firmPtr;

			if( firmMine->raw_id &&
				 firmMine->stock_qty > firmMine->max_stock_qty / 5 )
			{
				raw_res[firmMine->raw_id]->add_raw_supply_firm(firmRecno);
			}
		}

		//-------- market place as a potential supplier ------//

		else if( firmPtr->firm_id == FIRM_MARKET )
		{
			firmMarket = (FirmMarket*) firmPtr;

			MarketGoods* marketGoods = firmMarket->market_goods_array;

			for( int i=0 ; i<MAX_MARKET_GOODS ; i++, marketGoods++ )
			{
				if( marketGoods->stock_qty > MAX_MARKET_STOCK / 5 )
				{
					if( marketGoods->product_raw_id )
						raw_res[marketGoods->product_raw_id]->add_product_supply_firm(firmRecno);

					else if( marketGoods->raw_id )
						raw_res[marketGoods->raw_id]->add_raw_supply_firm(firmRecno);
				}
			}
		}
	}
}
//-------- End of function RawRes::update_supply_firm --------//


//------- Begin of function RawInfo::RawInfo -----------//

RawInfo::RawInfo() : raw_supply_firm_array(sizeof(short), 70), product_supply_firm_array(sizeof(short), 70)
{
}

//--------- End of function RawInfo::RawInfo -----------//


//------- Begin of function RawInfo::add_raw_supply_firm -----------//

void RawInfo::add_raw_supply_firm(short firmRecno)
{
	err_when( firm_array.is_deleted(firmRecno) );

	raw_supply_firm_array.linkin(&firmRecno);
}

//--------- End of function RawInfo::add_raw_supply_firm --------//


//------- Begin of function RawInfo::add_product_supply_firm -----------//

void RawInfo::add_product_supply_firm(short firmRecno)
{
	err_when( firm_array.is_deleted(firmRecno) );

	product_supply_firm_array.linkin(&firmRecno);
}

//--------- End of function RawInfo::add_product_supply_firm --------//


//---------- Begin of function RawRes::operator[] -----------//

RawInfo* RawRes::operator[](int rawId)
{
	err_if( rawId<1 || rawId>raw_count )
		err_now( "RawRes::operator[]" );

	return raw_info_array+rawId-1;
}

//------------ End of function RawRes::operator[] -----------//


//---------- Begin of function RawRes::put_small_raw_icon -----------//

void RawRes::put_small_raw_icon(int x, int y, int rawId)
{
	char* bitmapPtr = res_icon.read(MAX_RAW*3+rawId);

	Vga::active_buf->put_bitmap_trans(x, y, bitmapPtr);

	help.set_custom_help( x, y, x+RAW_SMALL_ICON_WIDTH-1, y+RAW_SMALL_ICON_HEIGHT-1,
								 _(raw_res[rawId]->name) );
}
//---------- End of function RawRes::put_small_raw_icon -----------//


//---------- Begin of function RawRes::put_small_product_icon -----------//

void RawRes::put_small_product_icon(int x, int y, int rawId)
{
	char* bitmapPtr = res_icon.read(MAX_RAW+rawId);

	Vga::active_buf->put_bitmap_trans(x, y, bitmapPtr);

	String str;

	str = product_name(rawId);

	help.set_custom_help( x, y, x+RAW_SMALL_ICON_WIDTH-1, y+RAW_SMALL_ICON_HEIGHT-1, str );
}
//---------- End of function RawRes::put_small_product_icon -----------//


const char *product_name_str[MAX_RAW] =
{
	N_("Clay Products"),
	N_("Copper Products"),
	N_("Iron Products")
};
//---------- Begin of function RawRes::product_name -----------//

const char *RawRes::product_name(int rawId)
{
	return _(product_name_str[rawId-1]);
}
//---------- End of function RawRes::product_name -----------//


//------- Begin of function RawRes::init_prices -------//

void RawRes::init_prices()
{
	for( int i=0 ; i<MAX_RAW ; i++ )
	{
		raw_price_factor[i] = last_raw_price_factor[i] = 1.0f;
		raw_supply_ratio[i] = 1.0f;
	}

	for( int i=0 ; i<MAX_PRODUCT ; i++ )
	{
		product_price_factor[i] = last_product_price_factor[i] = 1.0f;
		product_supply_ratio[i] = 1.0f;
	}

	for( int i=0 ; i<MAX_RAW+MAX_PRODUCT ; i++ )
	{
		for( int j=0 ; j<PRICE_HISTORY_MONTHS ; j++ )
			price_history[i][j] = 1.0f;
	}
}
//------- End of function RawRes::init_prices -------//


//------- Begin of function RawRes::next_month -------//

void RawRes::next_month()
{
	update_prices();
}
//------- End of function RawRes::next_month -------//


//------- Begin of static function price_from_ratio -------//
//
// The target price factor for a supply/demand ratio. The usual ratio
// keeps the classic price, oversupply lowers it, shortage raises it.
//
// <float> normalRatio - the usual ratio (RAW_NORMAL_SUPPLY_RATIO,
//                        PRODUCT_NORMAL_SUPPLY_RATIO)
//
static float price_from_ratio(float supplyRatio, float normalRatio)
{
	float factor = powf( normalRatio / MAX(supplyRatio, 0.01f), 1.5f );		// 1.5: booms and slumps

	return MAX( 0.25f, MIN(factor, 3.0f) );
}
//------- End of static function price_from_ratio -------//


//------- Begin of function RawRes::update_prices -------//
//
// Called once a month. Measures the world-wide supply and demand of each
// raw material and product and moves the prices towards the balance.
//
// Products: supply = last month's production of all factories plus a
//           sixth of all stocks; demand = what all towns linked to a
//           market want to buy in a month.
// Raw:      supply = last month's output of all mines plus a sixth of
//           all stocks; demand = what all factories could process in a
//           month.
//
void RawRes::update_prices()
{
	float rawSupply[MAX_RAW], rawStock[MAX_RAW], rawDemand[MAX_RAW];
	float productSupply[MAX_PRODUCT], productStock[MAX_PRODUCT], productDemand[MAX_PRODUCT];

	memset( rawSupply, 0, sizeof(rawSupply) );
	memset( rawStock, 0, sizeof(rawStock) );
	memset( rawDemand, 0, sizeof(rawDemand) );
	memset( productSupply, 0, sizeof(productSupply) );
	memset( productStock, 0, sizeof(productStock) );
	memset( productDemand, 0, sizeof(productDemand) );

	//------- supply and stocks of mines, factories and markets -------//

	for( int firmRecno=firm_array.size() ; firmRecno>0 ; firmRecno-- )
	{
		if( firm_array.is_deleted(firmRecno) )
			continue;

		Firm* firmPtr = firm_array[firmRecno];

		if( firmPtr->firm_id == FIRM_MINE )
		{
			FirmMine* firmMine = (FirmMine*) firmPtr;

			if( firmMine->raw_id )
			{
				rawSupply[firmMine->raw_id-1] += firmMine->last_month_production;
				rawStock[firmMine->raw_id-1]  += firmMine->stock_qty;
			}
		}
		else if( firmPtr->firm_id == FIRM_FACTORY )
		{
			FirmFactory* firmFactory = (FirmFactory*) firmPtr;

			if( firmFactory->product_raw_id )
			{
				int i = firmFactory->product_raw_id-1;

				productSupply[i] += firmFactory->last_month_production;
				productStock[i]  += firmFactory->stock_qty;
				rawStock[i]      += firmFactory->raw_stock_qty;

				//--- what the factory could process in a month (see FirmFactory::production) ---//

				rawDemand[i] += (float) 20 * firmFactory->productivity / 100 * 30 / PROCESS_GOODS_INTERVAL;
			}
		}
		else if( firmPtr->firm_id == FIRM_MARKET )
		{
			MarketGoods* marketGoods = ((FirmMarket*)firmPtr)->market_goods_array;

			for( int j=0 ; j<MAX_MARKET_GOODS ; j++, marketGoods++ )
			{
				if( marketGoods->product_raw_id )
					productStock[marketGoods->product_raw_id-1] += marketGoods->stock_qty;

				else if( marketGoods->raw_id )
					rawStock[marketGoods->raw_id-1] += marketGoods->stock_qty;
			}
		}
	}

	//------- demand of towns linked to a market -------//

	for( int townRecno=town_array.size() ; townRecno>0 ; townRecno-- )
	{
		if( town_array.is_deleted(townRecno) )
			continue;

		Town* townPtr = town_array[townRecno];

		int hasMarket = 0;

		for( int j=0 ; j<townPtr->linked_firm_count ; j++ )
		{
			if( firm_array[townPtr->linked_firm_array[j]]->firm_id == FIRM_MARKET )
			{
				hasMarket = 1;
				break;
			}
		}

		if( !hasMarket )
			continue;

		float townDemand = (float) townPtr->jobless_population * PEASANT_GOODS_MONTH_DEMAND
								 + (float) townPtr->worker_population() * WORKER_GOODS_MONTH_DEMAND;

		for( int i=0 ; i<MAX_PRODUCT ; i++ )
			productDemand[i] += townDemand * demand_factor(i+1);
	}

	//------- move the prices towards the balance -------//

	const float STOCK_SHARE = 1.0f / 6;		// stocks count as supply spread over half a year
	const float PRICE_SPEED = config_adv.dynamic_prices ? 0.2f : 0.0f;		// the share of the way to the target price per month, 0 = classic fixed prices

	for( int i=0 ; i<MAX_RAW ; i++ )
	{
		last_raw_price_factor[i] = raw_price_factor[i];

		if( rawDemand[i] > 0 )
		{
			raw_supply_ratio[i] = (rawSupply[i] + rawStock[i] * STOCK_SHARE) / rawDemand[i];
			raw_price_factor[i] += (price_from_ratio(raw_supply_ratio[i], RAW_NORMAL_SUPPLY_RATIO) - raw_price_factor[i]) * PRICE_SPEED;
		}
	}

	for( int i=0 ; i<MAX_PRODUCT ; i++ )
	{
		last_product_price_factor[i] = product_price_factor[i];

		if( productDemand[i] > 0 )
		{
			product_supply_ratio[i] = (productSupply[i] + productStock[i] * STOCK_SHARE) / productDemand[i];
			product_price_factor[i] += (price_from_ratio(product_supply_ratio[i], PRODUCT_NORMAL_SUPPLY_RATIO) - product_price_factor[i]) * PRICE_SPEED;
		}
	}

	//------- price history for the market price report -------//

	for( int i=0 ; i<MAX_RAW+MAX_PRODUCT ; i++ )
	{
		memmove( price_history[i], price_history[i]+1, sizeof(float) * (PRICE_HISTORY_MONTHS-1) );

		price_history[i][PRICE_HISTORY_MONTHS-1] = i < MAX_RAW ? raw_price_factor[i] : product_price_factor[i-MAX_RAW];
	}

	AI_LOG(0, "PRICES",
		"raw1=%d raw2=%d raw3=%d prod1=%d prod2=%d prod3=%d"
		" raw_ratio1=%d raw_ratio2=%d raw_ratio3=%d prod_ratio1=%d prod_ratio2=%d prod_ratio3=%d",		// all in percent
		(int)(raw_price_factor[0]*100), (int)(raw_price_factor[1]*100), (int)(raw_price_factor[2]*100),
		(int)(product_price_factor[0]*100), (int)(product_price_factor[1]*100), (int)(product_price_factor[2]*100),
		(int)(raw_supply_ratio[0]*100), (int)(raw_supply_ratio[1]*100), (int)(raw_supply_ratio[2]*100),
		(int)(product_supply_ratio[0]*100), (int)(product_supply_ratio[1]*100), (int)(product_supply_ratio[2]*100));
}
//------- End of function RawRes::update_prices -------//


//------- Begin of function RawRes::raw_price -------//

float RawRes::raw_price(int rawId)
{
	return RAW_PRICE * raw_price_factor[rawId-1];
}

float RawRes::product_price(int rawId)
{
	return PRODUCT_PRICE * product_price_factor[rawId-1];
}

float RawRes::consumer_price(int rawId)
{
	return CONSUMER_PRICE * product_price_factor[rawId-1];
}
//------- End of function RawRes::raw_price -------//


//------- Begin of function RawRes::demand_factor -------//
//
// Towns buy less of expensive products and more of cheap ones:
// 3x price -> 0.6x demand, 0.25x price -> 1.5x demand.
//
float RawRes::demand_factor(int rawId)
{
	float factor = 1.0f / sqrtf( product_price_factor[rawId-1] );

	return MAX( 0.6f, MIN(factor, 1.5f) );
}
//------- End of function RawRes::demand_factor -------//


//------- Begin of function RawRes::local_price_factor -------//
//
// An empty market sells 25% dearer, a full one 25% cheaper.
//
float RawRes::local_price_factor(float stockQty, float maxStockQty)
{
	if( maxStockQty <= 0 || !config_adv.dynamic_prices )
		return 1.0f;

	float fill = MAX( 0.0f, MIN(stockQty / maxStockQty, 1.0f) );

	return 1.25f - 0.5f * fill;
}
//------- End of function RawRes::local_price_factor -------//
