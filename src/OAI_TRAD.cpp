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

//Filename   : OAI_TRAD.CPP
//Description: AI - process trading

#include <ALL.h>
#include <OU_CARA.h>
#include <OF_MARK.h>
#include <ONATION.h>
#include <ORAWRES.h>

//--------- Begin of function Nation::think_trading --------//

void Nation::think_trading()
{
}
//---------- End of function Nation::think_trading --------//




//--------- Begin of function Nation::ai_import_share --------//
//
// Which share of the offered goods the AI buys from another kingdom at
// the given price. The AI compares what it will get for the goods (the
// price of the product sold to towns) with what it pays. At the classic
// prices a product sells for 2x and a raw material for 4x of its import
// price. If the margin falls below that, the AI buys less, below 40%
// of it nothing.
//
// Human kingdoms always take what their trade routes deliver.
//
// <int>   isRaw      - whether the goods are raw materials
// <int>   rawId      - raw id. of the goods (or of the product)
// <float> unitPrice  - the price per unit
//
// return: <float> 0 to 1
//
float Nation::ai_import_share(int isRaw, int rawId, float unitPrice)
{
	if( !is_ai() || unitPrice <= 0 )
		return 1.0f;

	float classicMargin = isRaw ? (float) CONSUMER_PRICE / RAW_PRICE : (float) CONSUMER_PRICE / PRODUCT_PRICE;

	float margin = raw_res.consumer_price(rawId) / unitPrice / classicMargin;		// 1 = as good as at classic prices

	float share = (margin - 0.4f) / 0.6f;

	return MAX( 0.0f, MIN(share, 1.0f) );
}
//---------- End of function Nation::ai_import_share --------//
