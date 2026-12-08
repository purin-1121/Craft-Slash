#pragma once

// イージング関数用名前空間
namespace Easing
{
	/**
	*@brief リニア関数
	*
	* @param now	     経過時間
	* @param destination 開始地点
	* @param distance    目的地までの距離
	* @param max	     最大時間
	*
	*/
	inline float Linear(float now, float destination, float  distance, float max)
	{
		return distance * now / max + destination;
	}

	inline float Judge(float t)
	{
		return std::min(1.0f, std::max(t, 0.0f));
	}

	namespace In
	{
		/**
		*@brief InQuad
		* 
		* 
		*/
		inline float Quad(float now, float max)
		{
			float t = Judge(now / max);
			return t * t;
		}
	}

	namespace Out
	{
		/**
		* @brief イーズアウト関数
		* 
		* @param now	     経過時間
		* @param destination 開始地点
		* @param distance    目的地までの距離
		* @param max	     最大時間
		* 
		*/
		inline float Quad(float now, float max)
		{
			float t = Judge(now / max);
			return 1.0f - (1.0f - t) * (1.0f - t);
		}
	}



}

