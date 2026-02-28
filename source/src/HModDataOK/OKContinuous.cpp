#include <HModDataOK/OKContinuous.h>
#include <jl_lib.h>
using namespace std;

OKContinuous::OKContinuous()
{}

OKContinuous::OKContinuous(string market, int idate)
:interval_(1)
{
	int delayOpen = 0;
	int delayClose = 0;
	if( "CL" == market )
		delayClose = 15 * 60;
	sessions_ = Sessions(market, idate, delayOpen, delayClose);

	msecOpen_ = mto::msecOpen(market, idate);
	msecClose_ = mto::msecClose(market, idate);
	if( "CL" == market )
		msecClose_ -= delayClose * 1000;

	N_ = (msecClose_ - msecOpen_) / (interval_ * 1000);
	vCount_ = vector<int>(N_);
}

void OKContinuous::add(int msecs)
{
	int n = (msecs - msecOpen_) / 1000 / interval_;
	if( n > 0 && n < N_ )
		++vCount_[n];
	return;
}

bool OKContinuous::isGood(string& message, int min_count, int max_gap_length, int max_gap_length_sum, string source)
{
	int gap_begins = 0;
	int gap_length = 0;
	bool no_data = true;
	multimap<int, string> mGapMessage;

	int imin = ceil(2.0*60.0/interval_); // Remove 2 minute auction period.
	int imax = N_ - imin - 1;
	for( int i = imin; i <= imax; ++i )
	{
		int sec_bin_low = msecOpen_ / 1000 + i*interval_;
		int sec_bin_high = msecOpen_ / 1000 + (i + 1) * interval_;

		bool is_gap = vCount_[i] < min_count;
		bool is_break = !sessions_.inSession(sec_bin_low * 1000) && !sessions_.inSession(sec_bin_high * 1000 - 1);
		bool is_end = (i == imax);

		if( gap_length == 0 && is_gap && !is_break ) // new gap
		{
			gap_begins = sec_bin_low;
			gap_length = interval_;
		}
		else if( gap_length > 0 && is_gap && !is_break && !is_end ) // continuing gap
		{
			gap_length += interval_; 
		}
		else if( gap_length > 0 && (!is_gap || is_break || is_end) ) // end of gap
		{
			if( gap_length > max_gap_length )
			{
				char this_message[40];
				if( !is_end && !no_data ) // intraday gap.
				{
					char timestamp[10];
					sprintf( timestamp, "%02d:%02d", gap_begins / 60 / 60, (gap_begins / 60) % 60 );
					{
						sprintf( this_message, "%d s gap %s", gap_length, timestamp );

						mGapMessage.insert(make_pair(gap_length, this_message));
					}
				}
				else if( !is_end && no_data ) // gap at the open.
				{
					string header = "No data until";
					{
						char timestamp[10];
						sprintf( timestamp, "%02d:%02d", sec_bin_low / 60 / 60, (sec_bin_low / 60) % 60 );
						sprintf( this_message, "%s %s", header.c_str(), timestamp );

						mGapMessage.insert(make_pair(gap_length, this_message));
					}
					no_data = false;
				}
				else if( !no_data ) // gap at the close.
				{
					string header = "No data after";
					char timestamp[10];
					sprintf( timestamp, "%02d:%02d", gap_begins / 60 / 60, (gap_begins / 60) % 60 );
					{
						sprintf( this_message, "%s %s", header.c_str(), timestamp );

						mGapMessage.insert(make_pair(gap_length, this_message));
					}
				}
			}
			gap_length = 0;
		}

		if( !is_gap )
			no_data = false;
	}

	// Count the gaps.
	int n_long_gaps = 0;
	int len_longest_gap = 0;
	int len_gap_sum = 0;
	string temp_message = "";
	for( multimap<int, string>::reverse_iterator it = mGapMessage.rbegin(); it != mGapMessage.rend(); ++it )
	{
		int len = it->first;
		string msg = it->second;

		if( len > max_gap_length )
		{
			len_gap_sum += len;
			++n_long_gaps;
		}

		if( len_longest_gap < len )
		{
			len_longest_gap = len;
			temp_message = msg;
		}
	}
	
	// Number of gaps.
	if( n_long_gaps > 1 )
	{
		char msg[40];
		sprintf(msg, ", %d gaps", n_long_gaps);
		temp_message += msg;
	}
	if( !message.empty() )
		temp_message = source + " " + message;

	bool good = true;
	if( no_data )
		good = false;
	else if( len_gap_sum > max_gap_length_sum )
	{
		good = false;
		message = temp_message;
	}

	// Print.
	printf("> %s Gap OK = %d, ", source.c_str(), good);
	int n_gap_printed = 0;
	int maxPrintGap = 6;
	for( multimap<int, string>::reverse_iterator it = mGapMessage.rbegin(); it != mGapMessage.rend() && n_gap_printed < maxPrintGap; ++it, ++n_gap_printed )
	{
		int len = it->first;
		string msg = it->second;
		printf("%s, ", msg.c_str());
	}
	if( mGapMessage.size() > maxPrintGap )
		printf("...");
	printf("\n");

	return good;
}