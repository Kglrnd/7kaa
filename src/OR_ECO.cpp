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

//Filename    : OINFOECO.CPP
//Description : Economy information screen

#include <OVGA.h>
#include <OSYS.h>
#include <OFONT.h>
#include <OIMGRES.h>
#include <OVBROWIF.h>
#include <OBUTTON.h>
#include <OFIRM.h>
#include <OFIRMRES.h>
#include <ORACERES.h>
#include <ONATION.h>
#include <OUNIT.h>
#include <OINFO.h>
#include <OMOUSE.h>
#include <OMISC.h>
#include <ORAWRES.h>
#include <OF_MINE.h>
#include <OF_FACT.h>
#include <OF_MARK.h>
#include <COLOR.h>
#include <math.h>
#include "gettext.h"

//------------- Define coordinations -----------//

enum { INCOME_BROWSE_X1 = ZOOM_X1+6,
		 INCOME_BROWSE_Y1 = ZOOM_Y1+6,
		 INCOME_BROWSE_X2 = ZOOM_X2-6,
		 INCOME_BROWSE_Y2 = INCOME_BROWSE_Y1+186
	  };

enum { EXPENSE_BROWSE_X1 = ZOOM_X1+6,
		 EXPENSE_BROWSE_Y1 = INCOME_BROWSE_Y2+6,
		 EXPENSE_BROWSE_X2 = ZOOM_X2-6,
		 EXPENSE_BROWSE_Y2 = ZOOM_Y2-30,
	  };

//----------- Define static variables ----------//

static VBrowseIF browse_income, browse_expense;

//----------- Define static functions ----------//

static void put_income_rec(int recNo, int x, int y, int refreshFlag);
static void put_expense_rec(int recNo, int x, int y, int refreshFlag);

static void disp_total();

//------- the economy report has two pages: finances and market prices -------//

enum { ECONOMY_PAGE_FINANCES, ECONOMY_PAGE_PRICES };

static int economy_page = ECONOMY_PAGE_FINANCES;
static int economy_page_changed = 0;

enum { PAGE_BUTTON_X1 = ZOOM_X2-6-112,		// in the bottom bar, right of the yearly balance
		 PAGE_BUTTON_X2 = ZOOM_X2-9 };

static void disp_page_button();
static void disp_prices();

//--------- Begin of function Info::disp_economy ---------//
//
void Info::disp_economy(int refreshFlag)
{
	if( economy_page_changed )
	{
		refreshFlag = INFO_REPAINT;
		economy_page_changed = 0;
	}

	if( economy_page == ECONOMY_PAGE_PRICES )
	{
		disp_prices();
		disp_page_button();
		return;
	}

	//------- display the income report -------//

	int x=INCOME_BROWSE_X1+9;
	int y=INCOME_BROWSE_Y1+4;

	vga_back.d3_panel_up(INCOME_BROWSE_X1, INCOME_BROWSE_Y1, INCOME_BROWSE_X2, INCOME_BROWSE_Y1+20 );

	font_san.put( x	 , y, _("Income Item") );
	font_san.put( x+350, y, _("Yearly Income") );

	int incomeCount;		// only display the cheat income if it amount is > 0

	if( nation_array[info.viewing_nation_recno]->income_365days(INCOME_CHEAT) > 0 &&
		 (sys.testing_session || info.viewing_nation_recno == nation_array.player_recno) )		// only display cheat amount in debug mode or cheat amount of the player's kingdom, do not display cheat amount on AI kingdoms
	{
		incomeCount = INCOME_TYPE_COUNT;
	}
	else
		incomeCount = INCOME_TYPE_COUNT-1;

	if( refreshFlag == INFO_REPAINT )
	{
		browse_income.init( INCOME_BROWSE_X1, INCOME_BROWSE_Y1+22, INCOME_BROWSE_X2, INCOME_BROWSE_Y2-20,
								0, 16, incomeCount, put_income_rec, 1 );

		browse_income.open(browse_income_recno);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}
	else
	{
		browse_income.paint();
		browse_income.open(browse_income_recno, incomeCount);
	}

	//------- display the expense report -------//

	x=EXPENSE_BROWSE_X1+9;
	y=EXPENSE_BROWSE_Y1+4;

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y1, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y1+20 );

	font_san.put( x	 , y, _("Expense Item") );
	font_san.put( x+350, y, _("Yearly Expense") );

	if( refreshFlag == INFO_REPAINT )
	{
		browse_expense.init( EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y1+22, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y2-20,
							0, 16, EXPENSE_TYPE_COUNT, put_expense_rec, 1 );

		browse_expense.open(browse_expense_recno);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}
	else
	{
		browse_expense.paint();
		browse_expense.open(browse_expense_recno, EXPENSE_TYPE_COUNT);		// if refreshFlag is INFO_UPDATE, keep the original top_rec_no of the browser
	}

	//--------- display total ----------//

	disp_total();

	disp_page_button();
}
//----------- End of function Info::disp_economy -----------//


//--------- Begin of function Info::detect_economy ---------//
//
void Info::detect_economy()
{
	//------- switch between finances and market prices -------//

	if( mouse.single_click( PAGE_BUTTON_X1, EXPENSE_BROWSE_Y2+5, PAGE_BUTTON_X2, ZOOM_Y2-8 ) )
	{
		economy_page = economy_page == ECONOMY_PAGE_FINANCES ? ECONOMY_PAGE_PRICES : ECONOMY_PAGE_FINANCES;
		economy_page_changed = 1;
		return;
	}

	if( economy_page == ECONOMY_PAGE_PRICES )
		return;

	if( browse_income.detect() )
		browse_income_recno = browse_income.recno();

	if( browse_expense.detect() )
		browse_expense_recno = browse_expense.recno();
}
//----------- End of function Info::detect_economy -----------//


//--------- Begin of static function disp_total ---------//
//
static void disp_total()
{
	//--- calculate the total income and expense ----//

	float totalIncome  = (float) 0;
	float totalExpense = (float) 0;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	int i;
	for( i=0 ; i<INCOME_TYPE_COUNT ; i++ )
		totalIncome  += nationPtr->income_365days(i);

	for( i=0 ; i<EXPENSE_TYPE_COUNT ; i++ )
		totalExpense += nationPtr->expense_365days(i);

	//---------- display total income ----------//

	vga_back.d3_panel_up(INCOME_BROWSE_X1, INCOME_BROWSE_Y2-18, INCOME_BROWSE_X2, INCOME_BROWSE_Y2 );

	int x=INCOME_BROWSE_X1+9;
	int y=INCOME_BROWSE_Y2-16;

	font_san.put( x, y, _("Total Yearly Income") );
	font_san.put( x+370, y, misc.format( (int) totalIncome, 2 ) );

	//---------- display total expense ----------//

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y2-18, EXPENSE_BROWSE_X2, EXPENSE_BROWSE_Y2 );

	x=EXPENSE_BROWSE_X1+9;
	y=EXPENSE_BROWSE_Y2-16;

	font_san.put( x, y, _("Total Yearly Expenses") );
	font_san.put( x+370, y, misc.format( (int) totalExpense, 2 ) );

	//----------- display the balance --------//

	y=EXPENSE_BROWSE_Y2+7;

	vga_back.d3_panel_up(EXPENSE_BROWSE_X1, EXPENSE_BROWSE_Y2+4, EXPENSE_BROWSE_X2, ZOOM_Y2-6 );

	font_san.put( x, y, _("Yearly Balance") );
	font_san.put( x+370, y, misc.format( (int)(totalIncome-totalExpense), 2 ) );
}
//----------- End of static function disp_total -----------//


//-------- Begin of static function put_income_rec --------//
//
static void put_income_rec(int recNo, int x, int y, int refreshFlag)
{
	//----- define income descriptions ------//

	static const char* income_des_array[INCOME_TYPE_COUNT] =
	{
		N_("Sale of Goods"),
		N_("Exports"),
		N_("Taxes"),
		N_("Recovered Treasure"),
		N_("Worker Income"),
		N_("Sale of Buildings"),
		N_("Aid/Tribute from Other Kingdoms"),
		N_("Cheating"),
	};

	//---------------------------------//

	x+=3;
	y+=3;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	font_san.put( x    , y, _(income_des_array[recNo-1]) );
	font_san.put( x+370, y, misc.format( (int) nationPtr->income_365days(recNo-1), 2 ) );
}
//----------- End of static function put_income_rec -----------//


//-------- Begin of static function put_expense_rec --------//
//
static void put_expense_rec(int recNo, int x, int y, int refreshFlag)
{
	//----- define expense descriptions -------//

	static const char* expense_des_array[EXPENSE_TYPE_COUNT] =
	{
		N_("General Costs"),
		N_("Spy Costs"),
		N_("Other Mobile Human Unit Costs"),
		N_("Caravan Costs"),
		N_("Weapons Costs"),
		N_("Ship Costs"),
		N_("Buildings Costs"),
		N_("Training Units"),
		N_("Hiring Units"),
		N_("Honoring Units"),
		N_("Foreign Worker Salaries"),
		N_("Grants to Your Villagers"),
		N_("Grants to Other Villagers"),
		N_("Imports"),
		N_("Aid/Tribute to Other Kingdoms"),
		N_("Bribes"),
	};

	//---------------------------------//

	x+=3;
	y+=3;

	Nation* nationPtr = nation_array[info.viewing_nation_recno];

	font_san.put( x    , y, _(expense_des_array[recNo-1]) );
	font_san.put( x+370, y, misc.format( (int) nationPtr->expense_365days(recNo-1), 2 ) );
}
//----------- End of static function put_expense_rec -----------//




//--------- Begin of static function disp_page_button ---------//
//
// The button in the bottom bar that switches between the two pages.
//
static void disp_page_button()
{
	vga_back.d3_panel_up( PAGE_BUTTON_X1, EXPENSE_BROWSE_Y2+6, PAGE_BUTTON_X2, ZOOM_Y2-9 );

	font_san.center_put( PAGE_BUTTON_X1, EXPENSE_BROWSE_Y2+6, PAGE_BUTTON_X2, ZOOM_Y2-9,
		economy_page == ECONOMY_PAGE_FINANCES ? _("Market Prices") : _("Finances") );
}
//----------- End of static function disp_page_button -----------//


//--------- Begin of static function format_price ---------//

static const char* format_price(float price)
{
	static char str[32];

	snprintf( str, sizeof(str), price < 10 ? "$%.2f" : "$%.1f", price );

	return str;
}
//----------- End of static function format_price -----------//


//--------- Begin of static function disp_price_chart ---------//
//
// Bars of the monthly world price over the last 24 months, on a
// logarithmic scale from 25% to 300%; the line marks the classic price.
//
static void disp_price_chart(int x1, int y1, int x2, int y2, float* history)
{
	vga_back.d3_panel_down( x1, y1, x2, y2 );

	int top = y1+3, bottom = y2-3;
	int height = bottom - top;

	const float LOG_MIN = logf(0.25f), LOG_MAX = logf(3.0f);

	int baseY = bottom - (int) (height * (0.0f - LOG_MIN) / (LOG_MAX - LOG_MIN));

	int barWidth = (x2-x1-4) / RawRes::PRICE_HISTORY_MONTHS;
	int x = x1+3;

	for( int i=0 ; i<RawRes::PRICE_HISTORY_MONTHS ; i++, x+=barWidth )
	{
		float factor = MAX( 0.25f, MIN(history[i], 3.0f) );

		int valueY = bottom - (int) (height * (logf(factor) - LOG_MIN) / (LOG_MAX - LOG_MIN));

		if( valueY < baseY )		// dearer than the classic price
			vga_back.bar( x, valueY, x+barWidth-2, baseY-1, VGA_YELLOW+2 );
		else if( valueY > baseY )	// cheaper
			vga_back.bar( x, baseY+1, x+barWidth-2, valueY, VGA_LIGHT_BLUE+2 );
	}

	vga_back.bar( x1+2, baseY, x2-2, baseY, V_BLACK );
}
//----------- End of static function disp_price_chart -----------//


//--------- Begin of static function disp_price_row ---------//
//
// One row of the market price page.
//
// <int> isRaw - whether it is a raw material or a product
// <int> rawId - raw id. of the goods
//
static void disp_price_row(int y, int isRaw, int rawId)
{
	enum { ROW_HEIGHT = 54 };

	int x = ZOOM_X1+6;

	vga_back.d3_panel_up( x, y, ZOOM_X2-6, y+ROW_HEIGHT-2 );

	//------- icon and name -------//

	vga_back.put_bitmap_trans( x+6, y+10, isRaw ? raw_res.large_raw_icon(rawId) : raw_res.large_product_icon(rawId) );

	font_san.put( x+44, y+4, isRaw ? _(raw_res[rawId]->name) : raw_res.product_name(rawId) );

	//------- the viewing kingdom's production and stock -------//

	float production=0, stock=0;
	int   viewingNationRecno = info.viewing_nation_recno;

	for( int i=firm_array.size() ; i>0 ; i-- )
	{
		if( firm_array.is_deleted(i) )
			continue;

		Firm* firmPtr = firm_array[i];

		if( firmPtr->nation_recno != viewingNationRecno )
			continue;

		if( firmPtr->firm_id == FIRM_MINE && isRaw && ((FirmMine*)firmPtr)->raw_id == rawId )
		{
			production += ((FirmMine*)firmPtr)->last_month_production;
			stock      += ((FirmMine*)firmPtr)->stock_qty;
		}
		else if( firmPtr->firm_id == FIRM_FACTORY && ((FirmFactory*)firmPtr)->product_raw_id == rawId )
		{
			if( isRaw )
				stock += ((FirmFactory*)firmPtr)->raw_stock_qty;
			else
			{
				production += ((FirmFactory*)firmPtr)->last_month_production;
				stock      += ((FirmFactory*)firmPtr)->stock_qty;
			}
		}
		else if( firmPtr->firm_id == FIRM_MARKET )
		{
			MarketGoods* marketGoods = isRaw ? ((FirmMarket*)firmPtr)->market_raw_array[rawId-1]
														: ((FirmMarket*)firmPtr)->market_product_array[rawId-1];
			if( marketGoods )
				stock += marketGoods->stock_qty;
		}
	}

	String str;

	str  = _("Output");
	str += " ";
	str += misc.format( (int) production );
	font_san.put( x+44, y+20, str );

	str  = _("Stock");
	str += " ";
	str += misc.format( (int) stock );
	font_san.put( x+44, y+36, str );

	//------- prices: between kingdoms, and for products in the shops -------//

	float factor     = isRaw ? raw_res.raw_price_factor[rawId-1] : raw_res.product_price_factor[rawId-1];
	float lastFactor = isRaw ? raw_res.last_raw_price_factor[rawId-1] : raw_res.last_product_price_factor[rawId-1];

	font_san.put( x+159, y+4, format_price( isRaw ? raw_res.raw_price(rawId) : raw_res.product_price(rawId) ) );

	if( !isRaw )
	{
		str  = _("Shops");
		str += " ";
		str += format_price( raw_res.consumer_price(rawId) );
		font_san.put( x+159, y+20, str );
	}

	//------- change since last month -------//

	int change = lastFactor > 0 ? (int) lroundf( (factor/lastFactor - 1.0f) * 100 ) : 0;
	char changeStr[16];

	snprintf( changeStr, sizeof(changeStr), "%+d%%", change );
	font_san.put( x+249, y+4, changeStr );

	//------- price chart over 24 months -------//

	disp_price_chart( x+299, y+3, x+299+24*5+5, y+ROW_HEIGHT-5,
							raw_res.price_history[isRaw ? rawId-1 : MAX_RAW+rawId-1] );

	//------- market situation: supply compared with the usual supply -------//

	float supplyLevel = isRaw ? raw_res.raw_supply_ratio[rawId-1] / RawRes::RAW_NORMAL_SUPPLY_RATIO
									  : raw_res.product_supply_ratio[rawId-1] / RawRes::PRODUCT_NORMAL_SUPPLY_RATIO;
	const char* situationStr;

	if( supplyLevel < 0.6f )
		situationStr = _("Very scarce");
	else if( supplyLevel < 0.85f )
		situationStr = _("Scarce");
	else if( supplyLevel <= 1.2f )
		situationStr = _("Balanced");
	else if( supplyLevel <= 1.8f )
		situationStr = _("Plentiful");
	else
		situationStr = _("Oversupply");

	font_san.put( x+433, y+4, situationStr );

	str  = _("Supply");
	str += " ";
	str += (int) lroundf(supplyLevel*100);
	str += "%";
	font_san.put( x+433, y+20, str );
}
//----------- End of static function disp_price_row -----------//


//--------- Begin of static function disp_prices ---------//
//
// The market price page: world prices of all goods, their trend over the
// last 24 months, the market situation and the viewing kingdom's
// production and stock.
//
static void disp_prices()
{
	int x1 = ZOOM_X1+6, x2 = ZOOM_X2-6;
	int x = x1+9;
	int y = ZOOM_Y1+6;

	//------- heading -------//

	vga_back.d3_panel_up( x1, y, x2, y+20 );

	font_san.put( x    , y+4, _("Goods") );
	font_san.put( x+150, y+4, _("Price") );
	font_san.put( x+240, y+4, _("Change") );
	font_san.put( x+290, y+4, _("Last 24 Months") );
	font_san.put( x+424, y+4, _("Market Situation") );

	y += 22;

	//------- raw materials, then products -------//

	for( int isRaw=1 ; isRaw>=0 ; isRaw-- )
	{
		vga_back.d3_panel_up( x1, y, x2, y+18 );
		font_san.put( x, y+2, isRaw ? _("Raw Materials (sold between kingdoms)") : _("Products (sold between kingdoms and in the shops)") );
		y += 20;

		for( int rawId=1 ; rawId<=MAX_RAW ; rawId++, y+=54 )
			disp_price_row( y, isRaw, rawId );
	}

	//------- explanation -------//

	vga_back.d3_panel_up( x1, y, x2, EXPENSE_BROWSE_Y2 );

	font_san.put_paragraph( x, y+4, x2-9, EXPENSE_BROWSE_Y2-2,
		_("Prices follow world-wide supply and demand and change every month. A full market sells 25% cheaper, an empty one 25% dearer. Towns buy less of expensive products. Output and stock are your kingdom's figures of the last month.") );

	//------- bottom bar -------//

	vga_back.d3_panel_up( x1, EXPENSE_BROWSE_Y2+4, x2, ZOOM_Y2-6 );
}
//----------- End of static function disp_prices -----------//
