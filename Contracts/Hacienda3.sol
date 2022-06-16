pragma solidity >= 0.6.6;

import '@uniswap/v2-periphery/contracts/libraries/UniswapV2Library.sol';
import '@uniswap/v2-core/contracts/interfaces/IUniswapV2Pair.sol';
import '@uniswap/v2-periphery/contracts/interfaces/IUniswapV2Router02.sol';
import '@uniswap/v2-core/contracts/interfaces/IUniswapV2ERC20.sol';


contract H3 {

    address private QuickswapRouterAddr = 0xa5E0829CaCEd8fFDD4De3c43696c57F7D7A678ff;
    address payable public owner;
    address[] autorized_addr;

    constructor() public {
        owner = payable(msg.sender);
    }

    modifier onlyOwner {
        require(msg.sender == owner, "Pedro se está enfadando....");
        _;
    }

    function abeja_check(IUniswapV2Router02 routerObj, address[] memory path) public returns (bool reverted) {

        uint256 path_length_int =path.length;
        // Invert path
        for (uint256 i = 0; i < path_length_int; i++){
            path[i] = path[path_length_int - i];
        }

        address token0 = path[0];
        uint balance_t0 = IUniswapV2ERC20(token0).balanceOf(address(this));


        // Check honeyPot
        try routerObj.swapExactTokensForTokens(balance_t0, 0, path, owner, block.timestamp) {
            require(1 == 2, "OK");
        } catch {
            require(1 == 2, "WINYE_POO"); // revierto
            return true; // just in case
        }

        return false; // just in case
    }

    // Needed to check revert reason
    function compareStrings(string memory a, string memory b) public view returns (bool) {
        return (keccak256(abi.encodePacked((a))) == keccak256(abi.encodePacked((b))));
    }

    function buy_h(uint ammout_t0, address[] memory path) onlyOwner public {

        address token0 = path[0];
        IUniswapV2Router02 router = IUniswapV2Router02(QuickswapRouterAddr);

        try IUniswapV2ERC20(token0).approve(address(QuickswapRouterAddr), ammout_t0){

        }catch{

        }

        //IUniswapV2ERC20(token0).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823);

        IUniswapV2ERC20(token0).transferFrom(owner, address(this), ammout_t0);

        router.swapExactTokensForTokens(ammout_t0, 0, path, address(this), block.timestamp);

        try this.abeja_check(router, path) {

        } catch Error(string memory reason) {
            string memory expected = "OK";

            if (!compareStrings(reason, expected)) {
                require(1 == 2, "WINYE_POO_CONFIRMED"); // revierto
            }
        }

    }


    function sell_(address[] memory path) public {

        address token0 = path[0];
        IUniswapV2Router02 router = IUniswapV2Router02(QuickswapRouterAddr);

        uint balance_t0 = IUniswapV2ERC20(token0).balanceOf(address(this));

        require(balance_t0 > 0, "NB");

        try IUniswapV2ERC20(token0).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823) {

        } catch {

        }

        router.swapExactTokensForTokens(balance_t0, 0, path, owner, block.timestamp);

    }


    function back(uint ammout_t0,uint server, address router_addr, address[] memory path) public {

        address token0 = path[0];
        IUniswapV2Router02 router = IUniswapV2Router02(router_addr);

        try IUniswapV2ERC20(token0).approve(address(router_addr), ammout_t0){

        }catch{

        }


        IUniswapV2ERC20(token0).transferFrom(owner, address(this), ammout_t0);


        router.swapExactTokensForTokens(ammout_t0, ammout_t0, path, owner, block.timestamp);
    }
}