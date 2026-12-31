<?php
/**
 * Plugin Name: SEED
 * Description: The SEED page with its screens, the installer for the M-VAVE FM-1 and a counter of installs. The counter keeps one number and nothing about visitors.
 * Version: 1.8
 * Author: Owi Mahn
 * License: MIT
 * Update URI: https://owimahn.de/seed/
 */
if ( ! defined( 'ABSPATH' ) ) {
	exit;
}
add_action( 'rest_api_init', function () {
	$read = function () {
		return rest_ensure_response( array( 'n' => (int) get_option( 'seed_installs', 0 ) ) );
	};
	register_rest_route( 'seed/v1', '/installs', array(
		array( 'methods' => 'GET', 'permission_callback' => '__return_true', 'callback' => $read ),
		array( 'methods' => 'POST', 'permission_callback' => '__return_true', 'callback' => function () use ( $read ) {
			global $wpdb;
			add_option( 'seed_installs', 0, '', false );
			$wpdb->query( $wpdb->prepare( "UPDATE {$wpdb->options} SET option_value = option_value + 1 WHERE option_name = %s", 'seed_installs' ) );
			wp_cache_delete( 'seed_installs', 'options' );
			return $read();
		} ),
	) );
} );

/* Activating makes the page once, next to Ghost Beat and with the same template. A page that is already there stays as it is. */
register_activation_hook( __FILE__, function () {
	add_option( 'seed_installs', 0, '', false );
	if ( get_page_by_path( 'seed' ) ) {
		return;
	}
	$like = get_page_by_path( 'ghost-beat' );
	$html = str_replace( '{{FILES}}', plugins_url( 'files/', __FILE__ ), file_get_contents( __DIR__ . '/page.html' ) );
	$page = array(
		'post_type'      => 'page',
		'post_status'    => 'publish',
		'post_title'     => 'SEED',
		'post_name'      => 'seed',
		'post_content'   => "<!-- wp:html -->\n" . $html . "\n<!-- /wp:html -->",
		'comment_status' => 'closed',
		'ping_status'    => 'closed',
		'post_parent'    => $like ? $like->post_parent : 0,
		'menu_order'     => $like ? $like->menu_order : 0,
	);
	$id = wp_insert_post( wp_slash( $page ) );
	$template = $like ? get_post_meta( $like->ID, '_wp_page_template', true ) : '';
	if ( $id && ! is_wp_error( $id ) && $template ) {
		update_post_meta( $id, '_wp_page_template', $template );
	}
} );

/* What a link to the page shows: the theme's header writes the same picture and text for every page, so they are changed here for this one. */
add_action( 'template_redirect', function () {
	if ( ! is_page( 'seed' ) ) {
		return;
	}
	ob_start( function ( $h ) {
		$d = 'A number is a song: a firmware for the M-VAVE FM-1 synthesizer that composes a whole dance track from every number up to 999 999 999. Write a loop on top, scan it into your browser, export 9 stems.';
		$new = array(
			'og:image'       => plugins_url( 'files/seed-preview.png', __FILE__ ),
			'og:title'       => 'SEED',
			'og:description' => $d,
			'og:locale'      => 'en_US',
			'description'    => $d,
		);
		foreach ( $new as $k => $v ) {
			$r = preg_replace_callback( '/(<meta\s[^>]*(?:property|name)="' . preg_quote( $k, '/' ) . '"[^>]*content=")[^"]*/i', function ( $m ) use ( $v ) {
				return $m[1] . esc_attr( $v );
			}, $h );
			$h = null === $r ? $h : $r;
		}
		/* a number in the address (the square on the FM-1's screen brings one): the player has to be there at once to take it */
		if ( ! empty( $_SERVER['QUERY_STRING'] ) ) {
			$h = str_replace( 'title="SEED, playable" loading="lazy"', 'title="SEED, playable"', $h );
		}
		/* a new version of the player gets a new address, so that no browser shows the old one */
		return str_replace( 'files/seed-play.html"', 'files/seed-play.html?' . filemtime( __DIR__ . '/files/seed-play.html' ) . '"', $h );
	} );
} );

/* The files of older versions are on GitHub: their old addresses here lead there. */
add_action( 'template_redirect', function () {
	$old = array( '071', '083' );
	if ( is_404() && preg_match( '~/seed/files/seed-v0-(\d{3})-(firmware|source)\.zip~', $_SERVER['REQUEST_URI'] ?? '', $m ) && in_array( $m[1], $old, true ) ) {
		$at = 'https://github.com/ascorbin/seed/';
		wp_redirect( 'firmware' === $m[2] ? $at . "releases/download/v0.{$m[1]}/SEED-v0.{$m[1]}.fwsc" : $at . "archive/refs/tags/v0.{$m[1]}.zip", 302 );
		exit;
	}
}, 1 );

add_filter( 'plugin_action_links_' . plugin_basename( __FILE__ ), function ( $links ) {
	$page = get_page_by_path( 'seed' );
	if ( $page ) {
		$links[] = '<a href="' . esc_url( get_permalink( $page ) ) . '">View page</a>';
	}
	return $links;
} );
