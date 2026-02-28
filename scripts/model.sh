#!/bin/bash

function valid_date {
(( $1 > 20000000 && $1 < 30000000 ))
}

function valid_range {
(( $1 > 20000000 && $1 < 30000000 && $2 > 20000000 && $2 < 30000000 && $1 <= $2 ))
}

# $1 = index|sample|fit|ana
case "$1" in
# -----------------------------------------------------------------------------
# index
# -----------------------------------------------------------------------------
	index)
		if (( $# == 4 )) && valid_range $3 $4; then
			mx index.conf -a "set ndatesFront $2" -a "set dateFrom $3" -a "set dateTo $4" > index_$2_$3.log 2>&1
		else
			echo "Usage: $0 index <ndatesFront> <dateFrom> <dateTo>"
			exit 1
		fi
		;;
# -----------------------------------------------------------------------------
# sample
# -----------------------------------------------------------------------------
	sample)
		if (( $# == 5 )) && valid_range $4 $5; then
			case "$2" in
				om)
					mx sample_om.conf -a "set ndatesFront $3" -a "set dateFrom $4" -a "set dateTo $5" > sample_om_$4_$5.log 2>&1
					;;
				tm)
					mx sample_tm.conf -a "set ndatesFront $3" -a "set dateFrom $4" -a "set dateTo $5" > sample_tm_$4_$5.log 2>&1
					;;
				ome)
					mx sample_ome.conf -a "set ndatesFront $3" -a "set dateFrom $4" -a "set dateTo $5" > sample_ome_$4_$5.log 2>&1
					;;
				*)
					echo "Usage: $0 sample <ndatesFront> <dateFrom> <dateTo>"
					exit 1
			esac
		else
			echo "Usage: $0 sample <ndatesFront> <dateFrom> <dateTo>"
		fi
		;;
# -----------------------------------------------------------------------------
# fit
# -----------------------------------------------------------------------------
	fit)
		if (( $# == 3 )) && valid_date $3; then
			case "$2" in
				om)
					mx fitom.conf -a "set udate $3" > fitom_u$3.log 2>&1
					;;
				tm)
					mx fittm.conf -a "set udate $3" > fittm_u$3.log 2>&1
					;;
				ome)
					mx fitome.conf -a "set udate $3" > fitome_u$3.log 2>&1
					;;
				*)
					echo "Usage: $0 fit om|tm|ome <udate>"
					exit 1
			esac
		else
			echo "Usage: $0 fit om|tm|ome <udate>"
		fi
		;;
# -----------------------------------------------------------------------------
# ana
# -----------------------------------------------------------------------------
	ana)
		if (( $# == 5 )) && valid_date $3 && valid_range $4 $5; then
			case "$2" in
				om)
					mx anaom.conf -a "set udate $3" -a "set dateFrom $4" -a "set dateTo $5" > anaom_u$3.log 2>&1
					;;
				tm)
					mx anatm.conf -a "set udate $3" -a "set dateFrom $4" -a "set dateTo $5" > anatm_u$3.log 2>&1
					;;
				ome)
					mx anaome.conf -a "set udate $3" -a "set dateFrom $4" -a "set dateTo $5" > anaome_u$3.log 2>&1
					;;
				*)
					echo "Usage: $0 ana om|tm|ome <udate> <dateFrom> <dateTo>"
					exit 1
			esac
		elif (( $# == 4 )) && valid_range $3 $4; then
			case "$2" in
				om)
					mx anaom_roll.conf -a "set udate 0" -a "set dateFrom $3" -a "set dateTo $4" > anaom_roll_$3_$4.log 2>&1
					;;
				tm)
					mx anatm_roll.conf -a "set udate 0" -a "set dateFrom $3" -a "set dateTo $4" > anatm_roll_$3_$4.log 2>&1
					;;
				ome)
					mx anaome_roll.conf -a "set udate 0" -a "set dateFrom $3" -a "set dateTo $4" > anaome_roll_$3_$4.log 2>&1
					;;
				*)
					echo "Usage: $0 ana_roll om|tm|ome <dateFrom> <dateTo>"
					exit 1
			esac
		else
			echo "Usage: $0 ana om|tm|ome <udate> <dateFrom> <dateTo>"
		fi
		;;
# -----------------------------------------------------------------------------
# Usage
# -----------------------------------------------------------------------------
	*)
		echo
		echo "Usage:"
		echo "  $0 index <ndatesFront> <dateFrom> <dateTo>"
		echo "  $0 sample om|tm|ome <ndatesFront> <dateFrom> <dateTo>"
		echo "  $0 fit om|tm|ome <udate>"
		echo "  $0 ana om|tm|ome <udate> <dateFrom> <dateTo>"
		echo "  $0 ana om|tm|ome <dateFrom> <dateTo>"
		exit 1
esac
exit 0

